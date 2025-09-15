#ifndef VPP_UPF_INTEGRATION_H
#define VPP_UPF_INTEGRATION_H

#include "pfcp_protocol.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

// VPP UPF Configuration
#define VPP_UPF_PFCP_PORT 8805
#define VPP_UPF_MAX_SESSIONS 1000
#define VPP_UPF_BUFFER_SIZE 4096

// Session States
typedef enum {
    SESSION_STATE_IDLE = 0,
    SESSION_STATE_ESTABLISHED = 1,
    SESSION_STATE_MODIFIED = 2,
    SESSION_STATE_DELETED = 3
} session_state_t;

// PFCP Session Structure
typedef struct {
    uint64_t seid;
    session_state_t state;
    struct in_addr upf_ip;
    uint16_t upf_port;
    time_t created_time;
    time_t last_activity;
    pthread_mutex_t mutex;
} pfcp_session_t;

// VPP UPF Context
typedef struct {
    int socket_fd;
    struct sockaddr_in upf_addr;
    pfcp_session_t sessions[VPP_UPF_MAX_SESSIONS];
    pthread_mutex_t sessions_mutex;
    uint32_t sequence_number;
    bool is_connected;
} vpp_upf_context_t;

// Function prototypes
int vpp_upf_init(vpp_upf_context_t *ctx, const char *upf_ip, uint16_t upf_port);
int vpp_upf_cleanup(vpp_upf_context_t *ctx);
int vpp_upf_connect(vpp_upf_context_t *ctx);
int vpp_upf_disconnect(vpp_upf_context_t *ctx);

// PFCP Association Management
int vpp_upf_association_setup(vpp_upf_context_t *ctx, const char *node_id);
int vpp_upf_association_release(vpp_upf_context_t *ctx);

// Session Management
int vpp_upf_session_establish(vpp_upf_context_t *ctx, uint64_t seid, const char *node_id);
int vpp_upf_session_modify(vpp_upf_context_t *ctx, uint64_t seid);
int vpp_upf_session_delete(vpp_upf_context_t *ctx, uint64_t seid);

// Message Handling
int vpp_upf_send_message(vpp_upf_context_t *ctx, const uint8_t *data, uint16_t length);
int vpp_upf_receive_message(vpp_upf_context_t *ctx, uint8_t *data, uint16_t *length);
int vpp_upf_handle_response(vpp_upf_context_t *ctx, const uint8_t *data, uint16_t length);

// Session Management Helpers
pfcp_session_t* vpp_upf_find_session(vpp_upf_context_t *ctx, uint64_t seid);
int vpp_upf_add_session(vpp_upf_context_t *ctx, uint64_t seid, struct in_addr upf_ip, uint16_t upf_port);
int vpp_upf_remove_session(vpp_upf_context_t *ctx, uint64_t seid);
int vpp_upf_update_session_state(vpp_upf_context_t *ctx, uint64_t seid, session_state_t state);

// Utility Functions
uint32_t vpp_upf_get_next_sequence_number(vpp_upf_context_t *ctx);
void vpp_upf_print_session_info(const pfcp_session_t *session);
void vpp_upf_print_context_info(const vpp_upf_context_t *ctx);

#endif // VPP_UPF_INTEGRATION_H