#include "vpp_upf_integration.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>

// Initialize VPP UPF context
int vpp_upf_init(vpp_upf_context_t *ctx, const char *upf_ip, uint16_t upf_port) {
    if (!ctx || !upf_ip) return -1;
    
    memset(ctx, 0, sizeof(vpp_upf_context_t));
    
    // Initialize socket
    ctx->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (ctx->socket_fd < 0) {
        perror("Failed to create socket");
        return -1;
    }
    
    // Setup UPF address
    ctx->upf_addr.sin_family = AF_INET;
    ctx->upf_addr.sin_port = htons(upf_port);
    if (inet_pton(AF_INET, upf_ip, &ctx->upf_addr.sin_addr) <= 0) {
        perror("Invalid UPF IP address");
        close(ctx->socket_fd);
        return -1;
    }
    
    // Initialize mutexes
    if (pthread_mutex_init(&ctx->sessions_mutex, NULL) != 0) {
        perror("Failed to initialize sessions mutex");
        close(ctx->socket_fd);
        return -1;
    }
    
    // Initialize sequence number
    ctx->sequence_number = 1;
    ctx->is_connected = false;
    
    printf("VPP UPF context initialized for %s:%d\n", upf_ip, upf_port);
    return 0;
}

// Cleanup VPP UPF context
int vpp_upf_cleanup(vpp_upf_context_t *ctx) {
    if (!ctx) return -1;
    
    // Close socket
    if (ctx->socket_fd >= 0) {
        close(ctx->socket_fd);
        ctx->socket_fd = -1;
    }
    
    // Cleanup sessions
    pthread_mutex_lock(&ctx->sessions_mutex);
    for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
        if (ctx->sessions[i].seid != 0) {
            pthread_mutex_destroy(&ctx->sessions[i].mutex);
            memset(&ctx->sessions[i], 0, sizeof(pfcp_session_t));
        }
    }
    pthread_mutex_unlock(&ctx->sessions_mutex);
    
    // Destroy mutexes
    pthread_mutex_destroy(&ctx->sessions_mutex);
    
    printf("VPP UPF context cleaned up\n");
    return 0;
}

// Connect to VPP UPF
int vpp_upf_connect(vpp_upf_context_t *ctx) {
    if (!ctx) return -1;
    
    // Test connection with a simple send
    uint8_t test_data[] = "test";
    ssize_t sent = sendto(ctx->socket_fd, test_data, sizeof(test_data), 0,
                         (struct sockaddr*)&ctx->upf_addr, sizeof(ctx->upf_addr));
    
    if (sent < 0) {
        perror("Failed to connect to VPP UPF");
        return -1;
    }
    
    ctx->is_connected = true;
    printf("Connected to VPP UPF\n");
    return 0;
}

// Disconnect from VPP UPF
int vpp_upf_disconnect(vpp_upf_context_t *ctx) {
    if (!ctx) return -1;
    
    ctx->is_connected = false;
    printf("Disconnected from VPP UPF\n");
    return 0;
}

// Setup PFCP Association
int vpp_upf_association_setup(vpp_upf_context_t *ctx, const char *node_id) {
    if (!ctx || !node_id) return -1;
    
    uint8_t buffer[VPP_UPF_BUFFER_SIZE];
    uint16_t length;
    uint8_t cause;
    
    // Create Association Setup Request
    if (pfcp_create_association_setup_request(buffer, &length, node_id, (uint32_t)time(NULL)) != 0) {
        printf("Failed to create association setup request\n");
        return -1;
    }
    
    // Send request
    if (vpp_upf_send_message(ctx, buffer, length) != 0) {
        printf("Failed to send association setup request\n");
        return -1;
    }
    
    // Receive response
    if (vpp_upf_receive_message(ctx, buffer, &length) != 0) {
        printf("Failed to receive association setup response\n");
        return -1;
    }
    
    // Parse response
    if (pfcp_parse_association_setup_response(buffer, length, &cause) != 0) {
        printf("Failed to parse association setup response\n");
        return -1;
    }
    
    if (cause == 0) {
        printf("PFCP Association established successfully\n");
        return 0;
    } else {
        printf("PFCP Association setup failed with cause: %d\n", cause);
        return -1;
    }
}

// Release PFCP Association
int vpp_upf_association_release(vpp_upf_context_t *ctx) {
    if (!ctx) return -1;
    
    // For simplicity, we'll just mark as disconnected
    ctx->is_connected = false;
    printf("PFCP Association released\n");
    return 0;
}

// Establish PFCP Session
int vpp_upf_session_establish(vpp_upf_context_t *ctx, uint64_t seid, const char *node_id) {
    if (!ctx || !node_id) return -1;
    
    uint8_t buffer[VPP_UPF_BUFFER_SIZE];
    uint16_t length;
    uint8_t cause;
    
    // Create Session Establishment Request
    if (pfcp_create_session_establishment_request(buffer, &length, seid, node_id) != 0) {
        printf("Failed to create session establishment request\n");
        return -1;
    }
    
    // Send request
    if (vpp_upf_send_message(ctx, buffer, length) != 0) {
        printf("Failed to send session establishment request\n");
        return -1;
    }
    
    // Receive response
    if (vpp_upf_receive_message(ctx, buffer, &length) != 0) {
        printf("Failed to receive session establishment response\n");
        return -1;
    }
    
    // Parse response
    if (pfcp_parse_session_establishment_response(buffer, length, &cause) != 0) {
        printf("Failed to parse session establishment response\n");
        return -1;
    }
    
    if (cause == 0) {
        // Add session to context
        if (vpp_upf_add_session(ctx, seid, ctx->upf_addr.sin_addr, ctx->upf_addr.sin_port) == 0) {
            vpp_upf_update_session_state(ctx, seid, SESSION_STATE_ESTABLISHED);
            printf("PFCP Session %lu established successfully\n", seid);
            return 0;
        }
    }
    
    printf("PFCP Session establishment failed with cause: %d\n", cause);
    return -1;
}

// Modify PFCP Session
int vpp_upf_session_modify(vpp_upf_context_t *ctx, uint64_t seid) {
    if (!ctx) return -1;
    
    uint8_t buffer[VPP_UPF_BUFFER_SIZE];
    uint16_t length;
    uint8_t cause;
    
    // Create Session Modification Request
    if (pfcp_create_session_modification_request(buffer, &length, seid) != 0) {
        printf("Failed to create session modification request\n");
        return -1;
    }
    
    // Send request
    if (vpp_upf_send_message(ctx, buffer, length) != 0) {
        printf("Failed to send session modification request\n");
        return -1;
    }
    
    // Receive response
    if (vpp_upf_receive_message(ctx, buffer, &length) != 0) {
        printf("Failed to receive session modification response\n");
        return -1;
    }
    
    // Parse response
    if (pfcp_parse_session_modification_response(buffer, length, &cause) != 0) {
        printf("Failed to parse session modification response\n");
        return -1;
    }
    
    if (cause == 0) {
        vpp_upf_update_session_state(ctx, seid, SESSION_STATE_MODIFIED);
        printf("PFCP Session %lu modified successfully\n", seid);
        return 0;
    }
    
    printf("PFCP Session modification failed with cause: %d\n", cause);
    return -1;
}

// Delete PFCP Session
int vpp_upf_session_delete(vpp_upf_context_t *ctx, uint64_t seid) {
    if (!ctx) return -1;
    
    uint8_t buffer[VPP_UPF_BUFFER_SIZE];
    uint16_t length;
    uint8_t cause;
    
    // Create Session Deletion Request
    if (pfcp_create_session_deletion_request(buffer, &length, seid) != 0) {
        printf("Failed to create session deletion request\n");
        return -1;
    }
    
    // Send request
    if (vpp_upf_send_message(ctx, buffer, length) != 0) {
        printf("Failed to send session deletion request\n");
        return -1;
    }
    
    // Receive response
    if (vpp_upf_receive_message(ctx, buffer, &length) != 0) {
        printf("Failed to receive session deletion response\n");
        return -1;
    }
    
    // Parse response
    if (pfcp_parse_session_deletion_response(buffer, length, &cause) != 0) {
        printf("Failed to parse session deletion response\n");
        return -1;
    }
    
    if (cause == 0) {
        vpp_upf_update_session_state(ctx, seid, SESSION_STATE_DELETED);
        vpp_upf_remove_session(ctx, seid);
        printf("PFCP Session %lu deleted successfully\n", seid);
        return 0;
    }
    
    printf("PFCP Session deletion failed with cause: %d\n", cause);
    return -1;
}

// Send message to VPP UPF
int vpp_upf_send_message(vpp_upf_context_t *ctx, const uint8_t *data, uint16_t length) {
    if (!ctx || !data) return -1;
    
    ssize_t sent = sendto(ctx->socket_fd, data, length, 0,
                         (struct sockaddr*)&ctx->upf_addr, sizeof(ctx->upf_addr));
    
    if (sent != length) {
        perror("Failed to send message to VPP UPF");
        return -1;
    }
    
    return 0;
}

// Receive message from VPP UPF
int vpp_upf_receive_message(vpp_upf_context_t *ctx, uint8_t *data, uint16_t *length) {
    if (!ctx || !data || !length) return -1;
    
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);
    
    ssize_t received = recvfrom(ctx->socket_fd, data, VPP_UPF_BUFFER_SIZE, 0,
                               (struct sockaddr*)&from_addr, &from_len);
    
    if (received < 0) {
        perror("Failed to receive message from VPP UPF");
        return -1;
    }
    
    *length = (uint16_t)received;
    return 0;
}

// Handle PFCP response
int vpp_upf_handle_response(vpp_upf_context_t *ctx, const uint8_t *data, uint16_t length) {
    if (!ctx || !data) return -1;
    
    pfcp_header_t header;
    if (pfcp_parse_header(data, &header) != 0) {
        printf("Failed to parse PFCP header\n");
        return -1;
    }
    
    printf("Received PFCP message: type=%d, seid=%lu, seq=%u\n",
           header.message_type, header.seid, header.sequence_number);
    
    return 0;
}

// Find session by SEID
pfcp_session_t* vpp_upf_find_session(vpp_upf_context_t *ctx, uint64_t seid) {
    if (!ctx) return NULL;
    
    pthread_mutex_lock(&ctx->sessions_mutex);
    for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
        if (ctx->sessions[i].seid == seid) {
            pthread_mutex_unlock(&ctx->sessions_mutex);
            return &ctx->sessions[i];
        }
    }
    pthread_mutex_unlock(&ctx->sessions_mutex);
    
    return NULL;
}

// Add session to context
int vpp_upf_add_session(vpp_upf_context_t *ctx, uint64_t seid, struct in_addr upf_ip, uint16_t upf_port) {
    if (!ctx) return -1;
    
    pthread_mutex_lock(&ctx->sessions_mutex);
    for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
        if (ctx->sessions[i].seid == 0) {
            ctx->sessions[i].seid = seid;
            ctx->sessions[i].state = SESSION_STATE_IDLE;
            ctx->sessions[i].upf_ip = upf_ip;
            ctx->sessions[i].upf_port = upf_port;
            ctx->sessions[i].created_time = time(NULL);
            ctx->sessions[i].last_activity = time(NULL);
            
            if (pthread_mutex_init(&ctx->sessions[i].mutex, NULL) != 0) {
                memset(&ctx->sessions[i], 0, sizeof(pfcp_session_t));
                pthread_mutex_unlock(&ctx->sessions_mutex);
                return -1;
            }
            
            pthread_mutex_unlock(&ctx->sessions_mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&ctx->sessions_mutex);
    
    printf("No free session slots available\n");
    return -1;
}

// Remove session from context
int vpp_upf_remove_session(vpp_upf_context_t *ctx, uint64_t seid) {
    if (!ctx) return -1;
    
    pthread_mutex_lock(&ctx->sessions_mutex);
    for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
        if (ctx->sessions[i].seid == seid) {
            pthread_mutex_destroy(&ctx->sessions[i].mutex);
            memset(&ctx->sessions[i], 0, sizeof(pfcp_session_t));
            pthread_mutex_unlock(&ctx->sessions_mutex);
            return 0;
        }
    }
    pthread_mutex_unlock(&ctx->sessions_mutex);
    
    return -1;
}

// Update session state
int vpp_upf_update_session_state(vpp_upf_context_t *ctx, uint64_t seid, session_state_t state) {
    if (!ctx) return -1;
    
    pfcp_session_t *session = vpp_upf_find_session(ctx, seid);
    if (!session) return -1;
    
    pthread_mutex_lock(&session->mutex);
    session->state = state;
    session->last_activity = time(NULL);
    pthread_mutex_unlock(&session->mutex);
    
    return 0;
}

// Get next sequence number
uint32_t vpp_upf_get_next_sequence_number(vpp_upf_context_t *ctx) {
    if (!ctx) return 0;
    
    return ctx->sequence_number++;
}

// Print session information
void vpp_upf_print_session_info(const pfcp_session_t *session) {
    if (!session) return;
    
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &session->upf_ip, ip_str, INET_ADDRSTRLEN);
    
    printf("Session SEID: %lu\n", session->seid);
    printf("  State: %d\n", session->state);
    printf("  UPF IP: %s\n", ip_str);
    printf("  UPF Port: %d\n", session->upf_port);
    printf("  Created: %s", ctime(&session->created_time));
    printf("  Last Activity: %s", ctime(&session->last_activity));
}

// Print context information
void vpp_upf_print_context_info(const vpp_upf_context_t *ctx) {
    if (!ctx) return;
    
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ctx->upf_addr.sin_addr, ip_str, INET_ADDRSTRLEN);
    
    printf("VPP UPF Context:\n");
    printf("  UPF Address: %s:%d\n", ip_str, ntohs(ctx->upf_addr.sin_port));
    printf("  Socket FD: %d\n", ctx->socket_fd);
    printf("  Connected: %s\n", ctx->is_connected ? "Yes" : "No");
    printf("  Sequence Number: %u\n", ctx->sequence_number);
    
    int active_sessions = 0;
    pthread_mutex_lock(&ctx->sessions_mutex);
    for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
        if (ctx->sessions[i].seid != 0) {
            active_sessions++;
        }
    }
    pthread_mutex_unlock(&ctx->sessions_mutex);
    
    printf("  Active Sessions: %d\n", active_sessions);
}