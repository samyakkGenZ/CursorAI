#ifndef PFCP_PROTOCOL_H
#define PFCP_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>
#include <netinet/in.h>

// PFCP Version
#define PFCP_VERSION 1

// Message Types
#define PFCP_HEARTBEAT_REQUEST 1
#define PFCP_HEARTBEAT_RESPONSE 2
#define PFCP_PFD_MANAGEMENT_REQUEST 3
#define PFCP_PFD_MANAGEMENT_RESPONSE 4
#define PFCP_ASSOCIATION_SETUP_REQUEST 5
#define PFCP_ASSOCIATION_SETUP_RESPONSE 6
#define PFCP_ASSOCIATION_UPDATE_REQUEST 7
#define PFCP_ASSOCIATION_UPDATE_RESPONSE 8
#define PFCP_ASSOCIATION_RELEASE_REQUEST 9
#define PFCP_ASSOCIATION_RELEASE_RESPONSE 10
#define PFCP_VERSION_NOT_SUPPORTED_RESPONSE 11
#define PFCP_NODE_REPORT_REQUEST 12
#define PFCP_NODE_REPORT_RESPONSE 13
#define PFCP_SESSION_SET_DELETION_REQUEST 14
#define PFCP_SESSION_SET_DELETION_RESPONSE 15
#define PFCP_SESSION_ESTABLISHMENT_REQUEST 16
#define PFCP_SESSION_ESTABLISHMENT_RESPONSE 17
#define PFCP_SESSION_MODIFICATION_REQUEST 18
#define PFCP_SESSION_MODIFICATION_RESPONSE 19
#define PFCP_SESSION_DELETION_REQUEST 20
#define PFCP_SESSION_DELETION_RESPONSE 21
#define PFCP_SESSION_REPORT_REQUEST 22
#define PFCP_SESSION_REPORT_RESPONSE 23

// Information Element Types
#define PFCP_IE_CREATE_PDR 1
#define PFCP_IE_PDI 2
#define PFCP_IE_CREATE_FAR 3
#define PFCP_IE_FORWARDING_PARAMETERS 4
#define PFCP_IE_UPDATE_FORWARDING_PARAMETERS 5
#define PFCP_IE_CREATE_URR 6
#define PFCP_IE_CREATE_QER 7
#define PFCP_IE_CREATED_PDR 8
#define PFCP_IE_UPDATE_PDR 9
#define PFCP_IE_UPDATE_FAR 10
#define PFCP_IE_UPDATE_FORWARDING_PARAMETERS 11
#define PFCP_IE_UPDATE_BAR 12
#define PFCP_IE_CREATE_TRAFFIC_ENDPOINT 13
#define PFCP_IE_CREATED_TRAFFIC_ENDPOINT 14
#define PFCP_IE_UPDATE_TRAFFIC_ENDPOINT 15
#define PFCP_IE_REMOVE_TRAFFIC_ENDPOINT 16
#define PFCP_IE_CREATED_BAR 17
#define PFCP_IE_CREATE_URR 18
#define PFCP_IE_CREATED_URR 19
#define PFCP_IE_UPDATE_URR 20
#define PFCP_IE_REMOVE_URR 21
#define PFCP_IE_CREATE_QER 22
#define PFCP_IE_CREATED_QER 23
#define PFCP_IE_UPDATE_QER 24
#define PFCP_IE_REMOVE_QER 25
#define PFCP_IE_CAUSE 26
#define PFCP_IE_SOURCE_INTERFACE 27
#define PFCP_IE_F_TEID 28
#define PFCP_IE_NETWORK_INSTANCE 29
#define PFCP_IE_SDF_FILTER 30
#define PFCP_IE_APPLICATION_ID 31
#define PFCP_IE_GATE_STATUS 32
#define PFCP_IE_5QI 33
#define PFCP_IE_MBR 34
#define PFCP_IE_GBR 35
#define PFCP_IE_QER_CORRELATION_ID 36
#define PFCP_IE_PRECEDENCE 37
#define PFCP_IE_TRANSPORT_LEVEL_MARKING 38
#define PFCP_IE_VOLUME_THRESHOLD 39
#define PFCP_IE_TIME_THRESHOLD 40
#define PFCP_IE_QUOTA_HOLDING_TIME 41
#define PFCP_IE_QUERY_URR_REFERENCE 42
#define PFCP_IE_PACKET_RATE 43
#define PFCP_IE_OUTER_HEADER_CREATION 44
#define PFCP_IE_CREATE_BAR 45
#define PFCP_IE_CREATED_BAR 46
#define PFCP_IE_UPDATE_BAR 47
#define PFCP_IE_REMOVE_BAR 48
#define PFCP_IE_BAR_ID 49
#define PFCP_IE_CP_FUNCTION_F_SEID 50
#define PFCP_IE_USER_ID 51
#define PFCP_IE_APPLICATION_INSTANCE_ID 52
#define PFCP_IE_FLOW_INFORMATION 53
#define PFCP_IE_UE_IP_ADDRESS 54
#define PFCP_IE_PACKET_RATE_STATUS 55
#define PFCP_IE_CREATED_PDR 56
#define PFCP_IE_PDI 57
#define PFCP_IE_F_TEID 58
#define PFCP_IE_NETWORK_INSTANCE 59
#define PFCP_IE_SDF_FILTER 60
#define PFCP_IE_APPLICATION_ID 61
#define PFCP_IE_GATE_STATUS 62
#define PFCP_IE_5QI 63
#define PFCP_IE_MBR 64
#define PFCP_IE_GBR 65
#define PFCP_IE_QER_CORRELATION_ID 66
#define PFCP_IE_PRECEDENCE 67
#define PFCP_IE_TRANSPORT_LEVEL_MARKING 68
#define PFCP_IE_VOLUME_THRESHOLD 69
#define PFCP_IE_TIME_THRESHOLD 70
#define PFCP_IE_QUOTA_HOLDING_TIME 71
#define PFCP_IE_QUERY_URR_REFERENCE 72
#define PFCP_IE_PACKET_RATE 73
#define PFCP_IE_OUTER_HEADER_CREATION 74
#define PFCP_IE_CREATE_BAR 75
#define PFCP_IE_CREATED_BAR 76
#define PFCP_IE_UPDATE_BAR 77
#define PFCP_IE_REMOVE_BAR 78
#define PFCP_IE_BAR_ID 79
#define PFCP_IE_CP_FUNCTION_F_SEID 80
#define PFCP_IE_USER_ID 81
#define PFCP_IE_APPLICATION_INSTANCE_ID 82
#define PFCP_IE_FLOW_INFORMATION 83
#define PFCP_IE_UE_IP_ADDRESS 84
#define PFCP_IE_PACKET_RATE_STATUS 85

// PFCP Header Structure
typedef struct {
    uint8_t version:3;
    uint8_t spare:5;
    uint8_t message_type;
    uint16_t message_length;
    uint64_t seid;
    uint32_t sequence_number;
    uint8_t spare2;
} __attribute__((packed)) pfcp_header_t;

// Information Element Header
typedef struct {
    uint16_t type;
    uint16_t length;
} __attribute__((packed)) pfcp_ie_header_t;

// Node ID Information Element
typedef struct {
    pfcp_ie_header_t header;
    uint8_t node_id_type:4;
    uint8_t spare:4;
    union {
        struct in_addr ipv4;
        struct in6_addr ipv6;
        char fqdn[256];
    } node_id;
} __attribute__((packed)) pfcp_node_id_ie_t;

// F-SEID Information Element
typedef struct {
    pfcp_ie_header_t header;
    uint64_t seid;
    struct in_addr ipv4;
    struct in6_addr ipv6;
} __attribute__((packed)) pfcp_f_seid_ie_t;

// Cause Information Element
typedef struct {
    pfcp_ie_header_t header;
    uint8_t cause_value;
    uint8_t spare[3];
} __attribute__((packed)) pfcp_cause_ie_t;

// Recovery Time Stamp Information Element
typedef struct {
    pfcp_ie_header_t header;
    uint32_t recovery_time_stamp;
} __attribute__((packed)) pfcp_recovery_time_stamp_ie_t;

// Function prototypes
int pfcp_create_header(pfcp_header_t *header, uint8_t message_type, uint16_t length, uint64_t seid, uint32_t seq_num);
int pfcp_parse_header(const uint8_t *data, pfcp_header_t *header);
int pfcp_add_ie(uint8_t *buffer, uint16_t *offset, uint16_t type, uint16_t length, const void *data);
int pfcp_parse_ie(const uint8_t *data, uint16_t *offset, uint16_t *type, uint16_t *length, const void **value);

// Message creation functions
int pfcp_create_association_setup_request(uint8_t *buffer, uint16_t *length, const char *node_id, uint32_t recovery_time);
int pfcp_create_session_establishment_request(uint8_t *buffer, uint16_t *length, uint64_t seid, const char *node_id);
int pfcp_create_session_modification_request(uint8_t *buffer, uint16_t *length, uint64_t seid);
int pfcp_create_session_deletion_request(uint8_t *buffer, uint16_t *length, uint64_t seid);

// Message parsing functions
int pfcp_parse_association_setup_response(const uint8_t *data, uint16_t length, uint8_t *cause);
int pfcp_parse_session_establishment_response(const uint8_t *data, uint16_t length, uint8_t *cause);
int pfcp_parse_session_modification_response(const uint8_t *data, uint16_t length, uint8_t *cause);
int pfcp_parse_session_deletion_response(const uint8_t *data, uint16_t length, uint8_t *cause);

#endif // PFCP_PROTOCOL_H