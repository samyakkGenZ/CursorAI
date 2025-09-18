// PATCH: GetTaskDetails Implementation for 3GPP TS 103.221 part 1
// Add these additions to your existing server_analysis.c

// Additional error codes for GetTaskDetails
typedef enum {
    GENERIC_ERROR = 1000,
    SYNTAX_ERROR = 1010,
    TASK_NOT_FOUND = 1020,
    INTERNAL_ERROR = 1030
} error_code_t;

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
    
    // Additional validation can be added here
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
 * Initialize sample data (call this in main before starting server)
 */
void initialize_sample_data() {
    add_sample_task("0x12345678", "192.168.1.100", "0x1234567890ABCDEF", "0x12345678", 
                   "X2_X3", "10.0.0.1", "10.0.0.2");
    add_sample_task("0x87654321", "192.168.1.101", "0xFEDCBA0987654321", "0x87654321", 
                   "X2", "10.0.0.3", "10.0.0.4");
}

// MODIFICATION TO EXISTING http_handler function:
// Add this case to the existing http_handler function after the existing URL checks:

/*
    else if (strcmp(url, "/gettaskdetails") == 0)
        handle_gettaskdetails(json, response_buffer, sizeof(response_buffer));
*/

// MODIFICATION TO EXISTING main function:
// Add this call at the beginning of main() before starting the daemon:

/*
    // Initialize sample data
    initialize_sample_data();
*/