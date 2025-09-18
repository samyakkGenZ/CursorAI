#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <cjson/cJSON.h>
#include <time.h>

#define PORT 8443

typedef enum {
    GENERIC_ERROR = 1000,
    SYNTAX_ERROR = 1010,
    TASK_NOT_FOUND = 1020,
    INTERNAL_ERROR = 1030
}error_code_t;

typedef enum {
    ACTIVATE = 1,
    MODIFY = 2
}task_action_t;

/**
 * Structure for holding error information.
 */
typedef struct {
    char request_message_type[64];
    error_code_t error_code;
    char description[256];
} error_response;

// Task status structure
typedef struct {
    char provisioning_status[32];
    char last_intercept_time[64];
    unsigned long data_intercepted;
    char last_modification_time[64];
    unsigned int modification_count;
    char fault_list[512];
} task_status_t;

// Task details structure
typedef struct {
    char xid[64];
    char target_ip[16];
    char session_idx[18];
    char gtputeid[10];
    char delivery_type[16];
    char x2_destination[16];
    char x3_destination[16];
    char creation_time[64];
    char last_activity[64];
} task_details_t;

// Global task storage (in production, use proper database)
static task_details_t task_storage[100];
static task_status_t status_storage[100];
static int task_count = 0;

/**
 * Reading secondary memory files into primary memory
*/
char *read_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("Failed to open file");
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buffer = malloc(size + 1);
    if (!buffer) {
        perror("Failed to allocate memory");
        fclose(fp);
        return NULL;
    }

    fread(buffer, 1, size, fp);
    buffer[size] = '\0';
    fclose(fp);
    return buffer;
}

/**
 * Function to generate an error_response JSON string.
 */
char* create_error_response(const error_response *err_resp)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) return NULL;

    cJSON_AddStringToObject(root, "RequestMessageType", err_resp->request_message_type);

    cJSON *error_info = cJSON_CreateObject();
    if (!error_info) {
        cJSON_Delete(root);
        return NULL;
    }

    cJSON_AddNumberToObject(error_info, "ErrorCode", err_resp->error_code);

    if (strlen(err_resp->description) > 0) {
        cJSON_AddStringToObject(error_info, "Description", err_resp->description);
    }

    cJSON_AddItemToObject(root, "ErrorInformation", error_info);

    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return json_str;
}

int validate_hex_string(const char *str, int expected_len) {
    if (!str || strlen(str) != expected_len)
        return 0;

    if (!(str[0] == '0' && (str[1] == 'x' || str[1] == 'X')))
        return 0;

    for (int i = 2; i < expected_len; i++) {
        if (!isxdigit(str[i]))
            return 0;
    }
    return 1;
}

int validate_key_xid(cJSON *xid, error_response* err_resp)
{
    if (!cJSON_IsString(xid) || xid->valuestring == NULL) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Missing or invalid 'xid'");
        return 0;
    }
    return 1;
}

int validate_object_target_identifier(cJSON *target_identifier, error_response* err_resp)
{
    if (!cJSON_IsObject(target_identifier))
    {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Missing or invalid 'target_identifier' object");
        return 0;
    }

    cJSON *ipaddress = cJSON_GetObjectItemCaseSensitive(target_identifier, "ipaddress");
    cJSON *sessionidx = cJSON_GetObjectItemCaseSensitive(target_identifier, "sessionidx");
    cJSON *gtputeid = cJSON_GetObjectItemCaseSensitive(target_identifier, "gtputeid");

    if (!cJSON_IsString(ipaddress) || ipaddress->valuestring == NULL ||
        !cJSON_IsString(sessionidx) || sessionidx->valuestring == NULL ||
        !cJSON_IsString(gtputeid) || gtputeid->valuestring == NULL)
    {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"'target_identifier' must contain ""'ipaddress', 'sessionidx', and 'gtputeid'");
        return 0;
    }

    if (!validate_hex_string(gtputeid->valuestring, 10)) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Invalid 'gtputeid' format. Must be 0x followed by 8 hex digits.");
        return 0;
    }

    if (!validate_hex_string(sessionidx->valuestring, 18)) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Invalid 'sessionidx' format. Must be 0x followed by 16 hex digits.");
        return 0;
    }
    return 1;
}

int validate_key_delivery_type(cJSON *delivery_type, error_response* err_resp)
{
    if (!cJSON_IsString(delivery_type) || delivery_type->valuestring == NULL) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Missing or invalid 'delivery_type' (must be 'X2', 'X3', or 'X2_X3')");
        return 0;
    }
    if (strcmp(delivery_type->valuestring, "X2") != 0 &&
        strcmp(delivery_type->valuestring, "X3") != 0 &&
        strcmp(delivery_type->valuestring, "X2_X3") != 0) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"'delivery_type' must be 'X2', 'X3', or 'X2_X3'");
        return 0;
    }
    return 1;
}

int validate_object_destination_identifiers(cJSON *destination_identifiers,error_response* err_resp)
{
    if (!cJSON_IsObject(destination_identifiers))
    {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"Missing or invalid 'destination_identifiers' object");
        return 0;
    }

    cJSON *X2 = cJSON_GetObjectItemCaseSensitive(destination_identifiers, "X2");
    cJSON *X3 = cJSON_GetObjectItemCaseSensitive(destination_identifiers, "X3");

    if (!cJSON_IsString(X2) || X2->valuestring == NULL || strlen(X2->valuestring) == 0 
        || !cJSON_IsString(X3) || X3->valuestring == NULL || strlen(X3->valuestring) == 0 )
    {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description,"'destination_identifiers' must contain ""'X2', and 'X3' ip address");
        return 0;
    }
    return 1;
}

/**
 * Validating JSON Recieved on /activate path
*/
int validate_activate_or_modify_json(cJSON *json, task_action_t action, char *response_buffer, size_t buffer_size)
{
    error_response err;
    memset(&err,0,sizeof(error_response));

    if(action == ACTIVATE)
    strcpy(err.request_message_type,"ActivateTask");
    else
    strcpy(err.request_message_type,"ModifyTask");

    if(!validate_key_xid(cJSON_GetObjectItemCaseSensitive(json, "xid"), &err))
        goto end;
    if(!validate_object_target_identifier(cJSON_GetObjectItemCaseSensitive(json, "target_identifier"), &err))
        goto end;
    if(!validate_key_delivery_type(cJSON_GetObjectItemCaseSensitive(json, "delivery_type"), &err))
        goto end;
    if(!validate_object_destination_identifiers(cJSON_GetObjectItemCaseSensitive(json, "destination_identifiers"), &err))
        goto end;

    end:
    if(err.error_code != 0){
        char* str = create_error_response(&err);
        printf("Error:%s\n",str);
        strcpy(response_buffer,str);
        free(str);
        return 0;
    }
    else
        return 1;
}

void print_parsed_request(cJSON *json)
{
    const char *xid = cJSON_GetObjectItemCaseSensitive(json, "xid")->valuestring;
    cJSON *target_identifier = cJSON_GetObjectItemCaseSensitive(json, "target_identifier");
    const char *ipaddress = cJSON_GetObjectItemCaseSensitive(target_identifier, "ipaddress")->valuestring;
    const char *sessionidx = cJSON_GetObjectItemCaseSensitive(target_identifier, "sessionidx")->valuestring;
    const char *gtputeid = cJSON_GetObjectItemCaseSensitive(target_identifier, "gtputeid")->valuestring;
    const char *delivery_type = cJSON_GetObjectItemCaseSensitive(json, "delivery_type")->valuestring;
    cJSON *destination_identifiers = cJSON_GetObjectItemCaseSensitive(json, "destination_identifiers");
    const char *X2 = cJSON_GetObjectItemCaseSensitive(destination_identifiers, "X2")->valuestring;
    const char *X3 = cJSON_GetObjectItemCaseSensitive(destination_identifiers, "X3")->valuestring;

    printf("Parsed Request:\n");
    printf("  XID: %s\n", xid);
    printf("    Target Identifier: \n");
    printf("      IP Address: %s\n", ipaddress);
    printf("      SessionIdx: %s\n", sessionidx);
    printf("      GTP-TEID: %s\n", gtputeid);
    printf("  Delivery Type: %s\n", delivery_type);
    printf("  Destination Identifiers:\n");
    printf("      X2: %s\n", X2);
    printf("      X3: %s\n", X3);
}

/**
 * Add a new task to storage (for testing purposes)
 */
void add_sample_task(const char* xid, const char* target_ip, const char* session_idx, 
                    const char* gtputeid, const char* delivery_type, 
                    const char* x2_dest, const char* x3_dest) {
    if (task_count >= 100) return;
    
    strncpy(task_storage[task_count].xid, xid, sizeof(task_storage[task_count].xid) - 1);
    strncpy(task_storage[task_count].target_ip, target_ip, sizeof(task_storage[task_count].target_ip) - 1);
    strncpy(task_storage[task_count].session_idx, session_idx, sizeof(task_storage[task_count].session_idx) - 1);
    strncpy(task_storage[task_count].gtputeid, gtputeid, sizeof(task_storage[task_count].gtputeid) - 1);
    strncpy(task_storage[task_count].delivery_type, delivery_type, sizeof(task_storage[task_count].delivery_type) - 1);
    strncpy(task_storage[task_count].x2_destination, x2_dest, sizeof(task_storage[task_count].x2_destination) - 1);
    strncpy(task_storage[task_count].x3_destination, x3_dest, sizeof(task_storage[task_count].x3_destination) - 1);
    
    // Set creation time
    time_t now = time(NULL);
    strftime(task_storage[task_count].creation_time, sizeof(task_storage[task_count].creation_time), 
             "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));
    strcpy(task_storage[task_count].last_activity, task_storage[task_count].creation_time);
    
    // Initialize status
    strcpy(status_storage[task_count].provisioning_status, "ACTIVE");
    strcpy(status_storage[task_count].last_intercept_time, task_storage[task_count].creation_time);
    status_storage[task_count].data_intercepted = 0;
    strcpy(status_storage[task_count].last_modification_time, task_storage[task_count].creation_time);
    status_storage[task_count].modification_count = 0;
    strcpy(status_storage[task_count].fault_list, "");
    
    task_count++;
}

/**
 * Find task by XID
 */
int find_task_by_xid(const char* xid, task_details_t** task, task_status_t** status) {
    for (int i = 0; i < task_count; i++) {
        if (strcmp(task_storage[i].xid, xid) == 0) {
            *task = &task_storage[i];
            *status = &status_storage[i];
            return 1;
        }
    }
    return 0;
}

/**
 * Validate GetTaskDetails request
 */
int validate_gettaskdetails_request(cJSON *json, error_response* err_resp) {
    strcpy(err_resp->request_message_type, "GetTaskDetails");
    
    // Validate XID
    cJSON *xid = cJSON_GetObjectItemCaseSensitive(json, "xid");
    if (!cJSON_IsString(xid) || xid->valuestring == NULL) {
        err_resp->error_code = SYNTAX_ERROR;
        strcpy(err_resp->description, "Missing or invalid 'xid' field");
        return 0;
    }
    
    return 1;
}

/**
 * Create TaskDetails JSON object
 */
cJSON* create_task_details_json(const task_details_t* task) {
    cJSON *task_details = cJSON_CreateObject();
    if (!task_details) return NULL;
    
    cJSON_AddStringToObject(task_details, "xid", task->xid);
    
    // Target Identifier
    cJSON *target_identifier = cJSON_CreateObject();
    cJSON_AddStringToObject(target_identifier, "ipaddress", task->target_ip);
    cJSON_AddStringToObject(target_identifier, "sessionidx", task->session_idx);
    cJSON_AddStringToObject(target_identifier, "gtputeid", task->gtputeid);
    cJSON_AddItemToObject(task_details, "target_identifier", target_identifier);
    
    cJSON_AddStringToObject(task_details, "delivery_type", task->delivery_type);
    
    // Destination Identifiers
    cJSON *destination_identifiers = cJSON_CreateObject();
    cJSON_AddStringToObject(destination_identifiers, "X2", task->x2_destination);
    cJSON_AddStringToObject(destination_identifiers, "X3", task->x3_destination);
    cJSON_AddItemToObject(task_details, "destination_identifiers", destination_identifiers);
    
    cJSON_AddStringToObject(task_details, "creation_time", task->creation_time);
    cJSON_AddStringToObject(task_details, "last_activity", task->last_activity);
    
    return task_details;
}

/**
 * Create TaskStatus JSON object
 */
cJSON* create_task_status_json(const task_status_t* status) {
    cJSON *task_status = cJSON_CreateObject();
    if (!task_status) return NULL;
    
    cJSON_AddStringToObject(task_status, "provisioning_status", status->provisioning_status);
    cJSON_AddStringToObject(task_status, "last_intercept_time", status->last_intercept_time);
    cJSON_AddNumberToObject(task_status, "data_intercepted", status->data_intercepted);
    cJSON_AddStringToObject(task_status, "last_modification_time", status->last_modification_time);
    cJSON_AddNumberToObject(task_status, "modification_count", status->modification_count);
    
    if (strlen(status->fault_list) > 0) {
        cJSON_AddStringToObject(task_status, "fault_list", status->fault_list);
    }
    
    return task_status;
}

/**
 * Handle GetTaskDetails request
 */
void handle_gettaskdetails(cJSON *json, char *response_buffer, size_t buffer_size) {
    error_response err;
    memset(&err, 0, sizeof(error_response));
    
    // Validate request
    if (!validate_gettaskdetails_request(json, &err)) {
        char* error_str = create_error_response(&err);
        strncpy(response_buffer, error_str, buffer_size - 1);
        response_buffer[buffer_size - 1] = '\0';
        free(error_str);
        return;
    }
    
    // Extract XID
    const char* xid = cJSON_GetObjectItemCaseSensitive(json, "xid")->valuestring;
    
    // Find task
    task_details_t* task = NULL;
    task_status_t* status = NULL;
    
    if (!find_task_by_xid(xid, &task, &status)) {
        err.error_code = TASK_NOT_FOUND;
        strcpy(err.description, "Task not found");
        char* error_str = create_error_response(&err);
        strncpy(response_buffer, error_str, buffer_size - 1);
        response_buffer[buffer_size - 1] = '\0';
        free(error_str);
        return;
    }
    
    // Create response JSON
    cJSON *response = cJSON_CreateObject();
    cJSON_AddStringToObject(response, "RequestMessageType", "GetTaskDetails");
    
    // Add TaskDetails
    cJSON *task_details = create_task_details_json(task);
    cJSON_AddItemToObject(response, "TaskDetails", task_details);
    
    // Add TaskStatus
    cJSON *task_status = create_task_status_json(status);
    cJSON_AddItemToObject(response, "TaskStatus", task_status);
    
    // Convert to string
    char *json_str = cJSON_PrintUnformatted(response);
    strncpy(response_buffer, json_str, buffer_size - 1);
    response_buffer[buffer_size - 1] = '\0';
    
    // Cleanup
    free(json_str);
    cJSON_Delete(response);
}

/**
 * Handling post path /activate
*/
void handle_activate(cJSON *json, char *response_buffer, size_t buffer_size)
{
    if (!validate_activate_or_modify_json(json, ACTIVATE, response_buffer, buffer_size))
        return;

    print_parsed_request(json);
    const char *xid = cJSON_GetObjectItemCaseSensitive(json, "xid")->valuestring;
    snprintf(response_buffer, buffer_size,
             "{\"status\":\"success\",\"message\":\"Activate processed successfully\",\"xid\":\"%s\"}",xid);
}

void handle_modify(cJSON *json, char *response_buffer, size_t buffer_size) {
    if (!validate_activate_or_modify_json(json, MODIFY ,response_buffer, buffer_size))
        return;

    print_parsed_request(json);
    const char *xid = cJSON_GetObjectItemCaseSensitive(json, "xid")->valuestring;
    snprintf(response_buffer, buffer_size,
             "{\"status\":\"success\",\"message\":\"Modify processed successfully\",\"xid\":\"%s\"}",xid);
}

void handle_deactivate(cJSON *json, char *response_buffer, size_t buffer_size) {
    error_response err;
    strcpy(err.request_message_type,"DeactivateTask");
    if(validate_key_xid(cJSON_GetObjectItemCaseSensitive(json, "xid"),&err))
    {
        const char *xid = cJSON_GetObjectItemCaseSensitive(json, "xid")->valuestring;
        snprintf(response_buffer, buffer_size,
                "{\"status\":\"success\",\"message\":\"Deactivate processed successfully\",\"xid\":\"%s\"}",xid);
    }
    else{
        char* str = create_error_response(&err);
        printf("Error:%s\n",str);
        strcpy(response_buffer,str);
        free(str);
    }
    return;
}

void handle_deactivateall(char *response_buffer, size_t buffer_size) {
    snprintf(response_buffer, buffer_size,
            "{\"status\":\"success\",\"message\":\"Deactivate All Tasks successfully\"}");
    return;
}

/**
 * Initialize sample data
 */
void initialize_sample_data() {
    add_sample_task("0x12345678", "192.168.1.100", "0x1234567890ABCDEF", "0x12345678", 
                   "X2_X3", "10.0.0.1", "10.0.0.2");
    add_sample_task("0x87654321", "192.168.1.101", "0xFEDCBA0987654321", "0x87654321", 
                   "X2", "10.0.0.3", "10.0.0.4");
}

/**
 * Handler function for http message
 * 1) POST 
 *      A) Activate[/activate]
 *      B) Modiify Task[/modify]
 *      C) Deactivate Task[/deactivate]
 *      D) GetTaskDetails[/gettaskdetails]
*/
static enum MHD_Result http_handler(void *cls,
                                    struct MHD_Connection *connection,
                                    const char *url,
                                    const char *method,
                                    const char *version,
                                    const char *upload_data,
                                    size_t *upload_data_size,
                                    void **con_cls)
{
    static char *post_data = NULL;
    static size_t data_size = 0;

    if (strcmp(method, "POST") != 0)
        return MHD_NO;

    if (*con_cls == NULL) {
        post_data = NULL;
        data_size = 0;
        *con_cls = (void *)1;
        return MHD_YES;
    }

    if (*upload_data_size > 0) {
        post_data = realloc(post_data, data_size + *upload_data_size + 1);
        memcpy(post_data + data_size, upload_data, *upload_data_size);
        data_size += *upload_data_size;
        post_data[data_size] = '\0';

        *upload_data_size = 0;
        return MHD_YES;
    }

    char response_buffer[1024];

    printf("##########################################################\n");
    printf("Received JSON on URL [%s]:\n%s\n", url, post_data);

    if(strcmp(url,"/deactivateall") == 0)
        handle_deactivateall(response_buffer, sizeof(response_buffer));
    else
    {
        cJSON *json = cJSON_Parse(post_data);    
        if (!json)
        {
            snprintf(response_buffer, sizeof(response_buffer),
                    "{\"status\":\"error\",\"message\":\"Invalid JSON format\"}");
            fprintf(stderr, "\nInvalid JSON :%s\n",cJSON_GetErrorPtr());	
        } 
        else
        {
            if (strcmp(url, "/activate") == 0)
                handle_activate(json, response_buffer, sizeof(response_buffer));
            else if (strcmp(url, "/modify") == 0)
                handle_modify(json, response_buffer, sizeof(response_buffer));
            else if (strcmp(url, "/deactivate") == 0)
                handle_deactivate(json, response_buffer, sizeof(response_buffer));
            else if (strcmp(url, "/gettaskdetails") == 0)
                handle_gettaskdetails(json, response_buffer, sizeof(response_buffer));
            else
                snprintf(response_buffer, sizeof(response_buffer),"{\"status\":\"error\",\"message\":\"Unknown endpoint\"}");
            cJSON_Delete(json);
        }
    }

    struct MHD_Response *response = MHD_create_response_from_buffer(
                                        strlen(response_buffer),
                                        (void *)response_buffer,
                                        MHD_RESPMEM_MUST_COPY);
    MHD_add_response_header(response, "Content-Type", "application/json");
    int ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);
    free(post_data);
    post_data = NULL;

    return ret;
}

/**
 * Main Function
 * 1) Reads the server key and certificate files into memory.
 * 2) Starts the upf(cc-poi) http server which can respond to http requests from SMF(cc-tf).
 * 3) Terminates http server and do cleanup at end.
*/

int main() {
    // Initialize sample data
    initialize_sample_data();
    
    char *key_pem = read_file("server.key");
    char *cert_pem = read_file("server.crt");

    if (!key_pem || !cert_pem) {
        fprintf(stderr, "Failed to load TLS key or certificate.\n");
        return 1;
    }

    struct MHD_Daemon *daemon = MHD_start_daemon(
        MHD_USE_THREAD_PER_CONNECTION,
        PORT,
        NULL, NULL,
        &http_handler, NULL,
        MHD_OPTION_HTTPS_MEM_KEY, key_pem,
        MHD_OPTION_HTTPS_MEM_CERT, cert_pem,
        MHD_OPTION_END);

    if (!daemon) {
        fprintf(stderr, "MHD_start_daemon failed: Could not start HTTPS server\n");
        free(key_pem);
        free(cert_pem);
        return 1;
    }

    printf("HTTPS server running on port %d\n", PORT);
    printf("Available endpoints:\n");
    printf("  POST /activate - Activate a task\n");
    printf("  POST /modify - Modify a task\n");
    printf("  POST /deactivate - Deactivate a task\n");
    printf("  POST /deactivateall - Deactivate all tasks\n");
    printf("  POST /gettaskdetails - Get task details\n");
    getchar();

    MHD_stop_daemon(daemon);
    free(key_pem);
    free(cert_pem);
    return 0;
}