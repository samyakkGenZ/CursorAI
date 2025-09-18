#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <cjson/cJSON.h>

#define PORT 8443

typedef enum {
    GENERIC_ERROR = 1000,
    SYNTAX_ERROR = 1010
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
 * Handler function for http message
 * 1) POST 
 *      A) Activate[/activate]
 *      B) Modiify Task[/modify]
 *      C) Deactivate Task[/deactivate]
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
    getchar();

    MHD_stop_daemon(daemon);
    free(key_pem);
    free(cert_pem);
    return 0;
}