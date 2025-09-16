#include <microhttpd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cjson/cJSON.h>
#include <time.h>
#include <errno.h>

#define PORT 8443
#define MAX_RESPONSE_SIZE 2048
#define MAX_LOG_SIZE 1024

// Response status codes
typedef enum {
    RESPONSE_SUCCESS = 0,
    RESPONSE_ERROR_INVALID_JSON = 1,
    RESPONSE_ERROR_MISSING_FIELDS = 2,
    RESPONSE_ERROR_INVALID_ACTION = 3,
    RESPONSE_ERROR_ACTIVATION_FAILED = 4,
    RESPONSE_ERROR_INTERNAL = 5
} response_status_t;

// Task types
typedef enum {
    TASK_ACTIVATE = 0,
    TASK_DEACTIVATE = 1,
    TASK_UNKNOWN = 2
} task_type_t;

// Utility to read file into memory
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

// Logging function
void log_message(const char *level, const char *message) {
    time_t now;
    time(&now);
    char *time_str = ctime(&now);
    time_str[strlen(time_str) - 1] = '\0'; // Remove newline
    
    printf("[%s] %s: %s\n", time_str, level, message);
}

// Validate required fields in JSON
int validate_activate_request(cJSON *json, char *error_msg) {
    if (!json) {
        strcpy(error_msg, "Invalid JSON structure");
        return 0;
    }

    // Check for required fields
    cJSON *ue = cJSON_GetObjectItemCaseSensitive(json, "ue");
    cJSON *action = cJSON_GetObjectItemCaseSensitive(json, "action");
    
    if (!cJSON_IsString(ue) || ue->valuestring == NULL) {
        strcpy(error_msg, "Missing or invalid 'ue' field");
        return 0;
    }
    
    if (!cJSON_IsString(action) || action->valuestring == NULL) {
        strcpy(error_msg, "Missing or invalid 'action' field");
        return 0;
    }
    
    if (strcmp(action->valuestring, "Activate") != 0) {
        strcpy(error_msg, "Invalid action type");
        return 0;
    }
    
    return 1;
}

// Process Activate task according to 3GPP TS 103.221 part 1
int process_activate_task(cJSON *json, char *response_buffer, size_t buffer_size) {
    char error_msg[256] = {0};
    
    // Validate request
    if (!validate_activate_request(json, error_msg)) {
        snprintf(response_buffer, buffer_size,
                "{\"status\":\"error\",\"code\":%d,\"message\":\"%s\"}",
                RESPONSE_ERROR_MISSING_FIELDS, error_msg);
        return RESPONSE_ERROR_MISSING_FIELDS;
    }
    
    // Extract UE information
    cJSON *ue = cJSON_GetObjectItemCaseSensitive(json, "ue");
    const char *ue_id = ue->valuestring;
    
    // Extract optional parameters
    cJSON *imsi = cJSON_GetObjectItemCaseSensitive(json, "imsi");
    cJSON *msisdn = cJSON_GetObjectItemCaseSensitive(json, "msisdn");
    cJSON *imei = cJSON_GetObjectItemCaseSensitive(json, "imei");
    cJSON *activation_type = cJSON_GetObjectItemCaseSensitive(json, "activationType");
    
    // Log activation attempt
    char log_msg[MAX_LOG_SIZE];
    snprintf(log_msg, sizeof(log_msg), 
             "Processing Activate task for UE: %s", ue_id);
    log_message("INFO", log_msg);
    
    // Simulate activation process
    // In a real implementation, this would interface with:
    // - HSS (Home Subscriber Server)
    // - MME (Mobility Management Entity)
    // - SGW (Serving Gateway)
    // - PGW (Packet Gateway)
    
    // Check if UE exists and is valid
    if (strlen(ue_id) == 0 || strlen(ue_id) > 50) {
        snprintf(response_buffer, buffer_size,
                "{\"status\":\"error\",\"code\":%d,\"message\":\"Invalid UE identifier\"}",
                RESPONSE_ERROR_ACTIVATION_FAILED);
        return RESPONSE_ERROR_ACTIVATION_FAILED;
    }
    
    // Simulate activation success (in real implementation, this would be actual network operations)
    time_t activation_time;
    time(&activation_time);
    
    // Build success response according to 3GPP TS 103.221 part 1
    snprintf(response_buffer, buffer_size,
            "{\"status\":\"success\",\"ue\":\"%s\",\"action\":\"Activate\","
            "\"activationTime\":%ld,\"result\":\"activated\""
            "%s%s%s%s}",
            ue_id, activation_time,
            imsi && cJSON_IsString(imsi) ? ",\"imsi\":\"" : "",
            imsi && cJSON_IsString(imsi) ? imsi->valuestring : "",
            imsi && cJSON_IsString(imsi) ? "\"" : "",
            msisdn && cJSON_IsString(msisdn) ? ",\"msisdn\":\"" : "",
            msisdn && cJSON_IsString(msisdn) ? msisdn->valuestring : "",
            msisdn && cJSON_IsString(msisdn) ? "\"" : "",
            imei && cJSON_IsString(imei) ? ",\"imei\":\"" : "",
            imei && cJSON_IsString(imei) ? imei->valuestring : "",
            imei && cJSON_IsString(imei) ? "\"" : "",
            activation_type && cJSON_IsString(activation_type) ? ",\"activationType\":\"" : "",
            activation_type && cJSON_IsString(activation_type) ? activation_type->valuestring : "",
            activation_type && cJSON_IsString(activation_type) ? "\"" : "");
    
    // Log successful activation
    snprintf(log_msg, sizeof(log_msg), 
             "Successfully activated UE: %s", ue_id);
    log_message("INFO", log_msg);
    
    return RESPONSE_SUCCESS;
}

// Enhanced POST handler with Activate task support
static enum MHD_Result post_handler(void *cls,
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
        if (!post_data) {
            log_message("ERROR", "Failed to allocate memory for POST data");
            return MHD_NO;
        }
        
        memcpy(post_data + data_size, upload_data, *upload_data_size);
        data_size += *upload_data_size;
        post_data[data_size] = '\0';

        *upload_data_size = 0;
        return MHD_YES;
    }

    // Process the complete POST data
    log_message("DEBUG", "Processing POST request");
    printf("Received JSON: %s\n", post_data);

    cJSON *json = cJSON_Parse(post_data);
    char response_buffer[MAX_RESPONSE_SIZE];
    response_status_t status = RESPONSE_ERROR_INTERNAL;

    if (!json) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr) {
            log_message("ERROR", "JSON parse error");
            printf("JSON Error: %s\n", error_ptr);
        }
        snprintf(response_buffer, sizeof(response_buffer),
                 "{\"status\":\"error\",\"code\":%d,\"message\":\"Invalid JSON format\"}",
                 RESPONSE_ERROR_INVALID_JSON);
        status = RESPONSE_ERROR_INVALID_JSON;
    } else {
        cJSON *action = cJSON_GetObjectItemCaseSensitive(json, "action");
        const char *action_str = (cJSON_IsString(action) && action->valuestring != NULL) 
                                ? action->valuestring : "unknown";

        printf("Action: %s\n", action_str);

        if (strcmp(action_str, "Activate") == 0) {
            status = process_activate_task(json, response_buffer, sizeof(response_buffer));
        } else {
            snprintf(response_buffer, sizeof(response_buffer),
                     "{\"status\":\"error\",\"code\":%d,\"message\":\"Unsupported action: %s\"}",
                     RESPONSE_ERROR_INVALID_ACTION, action_str);
            status = RESPONSE_ERROR_INVALID_ACTION;
        }

        cJSON_Delete(json);
    }

    // Create and send response
    struct MHD_Response *response = MHD_create_response_from_buffer(
                                        strlen(response_buffer),
                                        (void *)response_buffer,
                                        MHD_RESPMEM_MUST_COPY);

    if (!response) {
        log_message("ERROR", "Failed to create response");
        free(post_data);
        post_data = NULL;
        return MHD_NO;
    }

    // Set content type
    MHD_add_response_header(response, "Content-Type", "application/json");
    MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
    MHD_add_response_header(response, "Access-Control-Allow-Methods", "POST, OPTIONS");
    MHD_add_response_header(response, "Access-Control-Allow-Headers", "Content-Type");

    int ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);
    
    // Clean up
    free(post_data);
    post_data = NULL;
    data_size = 0;

    return ret;
}

// Handle OPTIONS requests for CORS
static enum MHD_Result options_handler(void *cls,
                                       struct MHD_Connection *connection,
                                       const char *url,
                                       const char *method,
                                       const char *version,
                                       const char *upload_data,
                                       size_t *upload_data_size,
                                       void **con_cls)
{
    if (strcmp(method, "OPTIONS") != 0)
        return MHD_NO;

    struct MHD_Response *response = MHD_create_response_from_buffer(0, NULL, MHD_RESPMEM_PERSISTENT);
    MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
    MHD_add_response_header(response, "Access-Control-Allow-Methods", "POST, OPTIONS");
    MHD_add_response_header(response, "Access-Control-Allow-Headers", "Content-Type");
    MHD_add_response_header(response, "Access-Control-Max-Age", "86400");

    int ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
    MHD_destroy_response(response);
    return ret;
}

int main() {
    log_message("INFO", "Starting 3GPP TS 103.221 Part 1 compliant HTTPS server");
    
    char *key_pem = read_file("server.key");
    char *cert_pem = read_file("server.crt");

    if (!key_pem || !cert_pem) {
        log_message("ERROR", "Failed to load TLS key or certificate");
        fprintf(stderr, "Failed to load TLS key or certificate.\n");
        return 1;
    }

    struct MHD_Daemon *daemon = MHD_start_daemon(
        MHD_USE_THREAD_PER_CONNECTION | MHD_USE_SSL,
        PORT,
        NULL, NULL,
        &post_handler, NULL,
        MHD_OPTION_HTTPS_MEM_KEY, key_pem,
        MHD_OPTION_HTTPS_MEM_CERT, cert_pem,
        MHD_OPTION_END);

    if (!daemon) {
        log_message("ERROR", "Failed to start HTTPS daemon");
        fprintf(stderr, "MHD_start_daemon failed: Could not start HTTPS server\n");
        free(key_pem);
        free(cert_pem);
        return 1;
    }

    printf("3GPP TS 103.221 Part 1 compliant HTTPS server running on port %d\n", PORT);
    printf("Supported actions: Activate\n");
    printf("Press Enter to stop the server...\n");
    getchar(); // Keep running until user presses Enter

    log_message("INFO", "Shutting down server");
    MHD_stop_daemon(daemon);
    free(key_pem);
    free(cert_pem);
    return 0;
}