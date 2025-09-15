#include "pfcp_protocol.h"
#include <string.h>
#include <arpa/inet.h>
#include <time.h>

// Create PFCP header
int pfcp_create_header(pfcp_header_t *header, uint8_t message_type, uint16_t length, uint64_t seid, uint32_t seq_num) {
    if (!header) return -1;
    
    header->version = PFCP_VERSION;
    header->spare = 0;
    header->message_type = message_type;
    header->message_length = htons(length);
    header->seid = htobe64(seid);
    header->sequence_number = htonl(seq_num);
    header->spare2 = 0;
    
    return 0;
}

// Parse PFCP header
int pfcp_parse_header(const uint8_t *data, pfcp_header_t *header) {
    if (!data || !header) return -1;
    
    memcpy(header, data, sizeof(pfcp_header_t));
    
    // Convert from network byte order
    header->message_length = ntohs(header->message_length);
    header->seid = be64toh(header->seid);
    header->sequence_number = ntohl(header->sequence_number);
    
    return 0;
}

// Add Information Element to buffer
int pfcp_add_ie(uint8_t *buffer, uint16_t *offset, uint16_t type, uint16_t length, const void *data) {
    if (!buffer || !offset) return -1;
    
    pfcp_ie_header_t ie_header;
    ie_header.type = htons(type);
    ie_header.length = htons(length);
    
    // Add IE header
    memcpy(buffer + *offset, &ie_header, sizeof(pfcp_ie_header_t));
    *offset += sizeof(pfcp_ie_header_t);
    
    // Add IE data
    if (data && length > 0) {
        memcpy(buffer + *offset, data, length);
        *offset += length;
    }
    
    return 0;
}

// Parse Information Element
int pfcp_parse_ie(const uint8_t *data, uint16_t *offset, uint16_t *type, uint16_t *length, const void **value) {
    if (!data || !offset || !type || !length || !value) return -1;
    
    pfcp_ie_header_t ie_header;
    memcpy(&ie_header, data + *offset, sizeof(pfcp_ie_header_t));
    
    *type = ntohs(ie_header.type);
    *length = ntohs(ie_header.length);
    *value = data + *offset + sizeof(pfcp_ie_header_t);
    
    *offset += sizeof(pfcp_ie_header_t) + *length;
    
    return 0;
}

// Create Association Setup Request
int pfcp_create_association_setup_request(uint8_t *buffer, uint16_t *length, const char *node_id, uint32_t recovery_time) {
    if (!buffer || !length || !node_id) return -1;
    
    uint16_t offset = 0;
    pfcp_header_t header;
    
    // Calculate total length
    uint16_t total_length = sizeof(pfcp_header_t) + 
                           sizeof(pfcp_ie_header_t) + sizeof(pfcp_node_id_ie_t) - sizeof(pfcp_ie_header_t) +
                           sizeof(pfcp_ie_header_t) + sizeof(pfcp_recovery_time_stamp_ie_t) - sizeof(pfcp_ie_header_t);
    
    // Create header
    pfcp_create_header(&header, PFCP_ASSOCIATION_SETUP_REQUEST, total_length, 0, 1);
    memcpy(buffer + offset, &header, sizeof(pfcp_header_t));
    offset += sizeof(pfcp_header_t);
    
    // Add Node ID IE
    pfcp_node_id_ie_t node_id_ie;
    node_id_ie.header.type = htons(PFCP_IE_NODE_ID);
    node_id_ie.header.length = htons(sizeof(pfcp_node_id_ie_t) - sizeof(pfcp_ie_header_t));
    node_id_ie.node_id_type = 0; // FQDN
    strncpy(node_id_ie.node_id.fqdn, node_id, sizeof(node_id_ie.node_id.fqdn) - 1);
    node_id_ie.node_id.fqdn[sizeof(node_id_ie.node_id.fqdn) - 1] = '\0';
    
    memcpy(buffer + offset, &node_id_ie, sizeof(pfcp_node_id_ie_t));
    offset += sizeof(pfcp_node_id_ie_t);
    
    // Add Recovery Time Stamp IE
    pfcp_recovery_time_stamp_ie_t recovery_ie;
    recovery_ie.header.type = htons(PFCP_IE_RECOVERY_TIME_STAMP);
    recovery_ie.header.length = htons(sizeof(pfcp_recovery_time_stamp_ie_t) - sizeof(pfcp_ie_header_t));
    recovery_ie.recovery_time_stamp = htonl(recovery_time);
    
    memcpy(buffer + offset, &recovery_ie, sizeof(pfcp_recovery_time_stamp_ie_t));
    offset += sizeof(pfcp_recovery_time_stamp_ie_t);
    
    *length = offset;
    return 0;
}

// Create Session Establishment Request
int pfcp_create_session_establishment_request(uint8_t *buffer, uint16_t *length, uint64_t seid, const char *node_id) {
    if (!buffer || !length || !node_id) return -1;
    
    uint16_t offset = 0;
    pfcp_header_t header;
    
    // Calculate total length
    uint16_t total_length = sizeof(pfcp_header_t) + 
                           sizeof(pfcp_ie_header_t) + sizeof(pfcp_f_seid_ie_t) - sizeof(pfcp_ie_header_t) +
                           sizeof(pfcp_ie_header_t) + sizeof(pfcp_node_id_ie_t) - sizeof(pfcp_ie_header_t);
    
    // Create header
    pfcp_create_header(&header, PFCP_SESSION_ESTABLISHMENT_REQUEST, total_length, seid, 1);
    memcpy(buffer + offset, &header, sizeof(pfcp_header_t));
    offset += sizeof(pfcp_header_t);
    
    // Add F-SEID IE
    pfcp_f_seid_ie_t f_seid_ie;
    f_seid_ie.header.type = htons(PFCP_IE_CP_FUNCTION_F_SEID);
    f_seid_ie.header.length = htons(sizeof(pfcp_f_seid_ie_t) - sizeof(pfcp_ie_header_t));
    f_seid_ie.seid = htobe64(seid);
    inet_pton(AF_INET, "192.168.1.100", &f_seid_ie.ipv4); // SMF IP
    
    memcpy(buffer + offset, &f_seid_ie, sizeof(pfcp_f_seid_ie_t));
    offset += sizeof(pfcp_f_seid_ie_t);
    
    // Add Node ID IE
    pfcp_node_id_ie_t node_id_ie;
    node_id_ie.header.type = htons(PFCP_IE_NODE_ID);
    node_id_ie.header.length = htons(sizeof(pfcp_node_id_ie_t) - sizeof(pfcp_ie_header_t));
    node_id_ie.node_id_type = 0; // FQDN
    strncpy(node_id_ie.node_id.fqdn, node_id, sizeof(node_id_ie.node_id.fqdn) - 1);
    node_id_ie.node_id.fqdn[sizeof(node_id_ie.node_id.fqdn) - 1] = '\0';
    
    memcpy(buffer + offset, &node_id_ie, sizeof(pfcp_node_id_ie_t));
    offset += sizeof(pfcp_node_id_ie_t);
    
    *length = offset;
    return 0;
}

// Create Session Modification Request
int pfcp_create_session_modification_request(uint8_t *buffer, uint16_t *length, uint64_t seid) {
    if (!buffer || !length) return -1;
    
    uint16_t offset = 0;
    pfcp_header_t header;
    
    // Calculate total length
    uint16_t total_length = sizeof(pfcp_header_t);
    
    // Create header
    pfcp_create_header(&header, PFCP_SESSION_MODIFICATION_REQUEST, total_length, seid, 1);
    memcpy(buffer + offset, &header, sizeof(pfcp_header_t));
    offset += sizeof(pfcp_header_t);
    
    *length = offset;
    return 0;
}

// Create Session Deletion Request
int pfcp_create_session_deletion_request(uint8_t *buffer, uint16_t *length, uint64_t seid) {
    if (!buffer || !length) return -1;
    
    uint16_t offset = 0;
    pfcp_header_t header;
    
    // Calculate total length
    uint16_t total_length = sizeof(pfcp_header_t);
    
    // Create header
    pfcp_create_header(&header, PFCP_SESSION_DELETION_REQUEST, total_length, seid, 1);
    memcpy(buffer + offset, &header, sizeof(pfcp_header_t));
    offset += sizeof(pfcp_header_t);
    
    *length = offset;
    return 0;
}

// Parse Association Setup Response
int pfcp_parse_association_setup_response(const uint8_t *data, uint16_t length, uint8_t *cause) {
    if (!data || !cause) return -1;
    
    pfcp_header_t header;
    if (pfcp_parse_header(data, &header) != 0) return -1;
    
    if (header.message_type != PFCP_ASSOCIATION_SETUP_RESPONSE) return -1;
    
    uint16_t offset = sizeof(pfcp_header_t);
    uint16_t ie_type, ie_length;
    const void *ie_value;
    
    while (offset < length) {
        if (pfcp_parse_ie(data, &offset, &ie_type, &ie_length, &ie_value) != 0) break;
        
        if (ie_type == PFCP_IE_CAUSE) {
            pfcp_cause_ie_t *cause_ie = (pfcp_cause_ie_t *)ie_value;
            *cause = cause_ie->cause_value;
            return 0;
        }
    }
    
    return -1;
}

// Parse Session Establishment Response
int pfcp_parse_session_establishment_response(const uint8_t *data, uint16_t length, uint8_t *cause) {
    if (!data || !cause) return -1;
    
    pfcp_header_t header;
    if (pfcp_parse_header(data, &header) != 0) return -1;
    
    if (header.message_type != PFCP_SESSION_ESTABLISHMENT_RESPONSE) return -1;
    
    uint16_t offset = sizeof(pfcp_header_t);
    uint16_t ie_type, ie_length;
    const void *ie_value;
    
    while (offset < length) {
        if (pfcp_parse_ie(data, &offset, &ie_type, &ie_length, &ie_value) != 0) break;
        
        if (ie_type == PFCP_IE_CAUSE) {
            pfcp_cause_ie_t *cause_ie = (pfcp_cause_ie_t *)ie_value;
            *cause = cause_ie->cause_value;
            return 0;
        }
    }
    
    return -1;
}

// Parse Session Modification Response
int pfcp_parse_session_modification_response(const uint8_t *data, uint16_t length, uint8_t *cause) {
    if (!data || !cause) return -1;
    
    pfcp_header_t header;
    if (pfcp_parse_header(data, &header) != 0) return -1;
    
    if (header.message_type != PFCP_SESSION_MODIFICATION_RESPONSE) return -1;
    
    uint16_t offset = sizeof(pfcp_header_t);
    uint16_t ie_type, ie_length;
    const void *ie_value;
    
    while (offset < length) {
        if (pfcp_parse_ie(data, &offset, &ie_type, &ie_length, &ie_value) != 0) break;
        
        if (ie_type == PFCP_IE_CAUSE) {
            pfcp_cause_ie_t *cause_ie = (pfcp_cause_ie_t *)ie_value;
            *cause = cause_ie->cause_value;
            return 0;
        }
    }
    
    return -1;
}

// Parse Session Deletion Response
int pfcp_parse_session_deletion_response(const uint8_t *data, uint16_t length, uint8_t *cause) {
    if (!data || !cause) return -1;
    
    pfcp_header_t header;
    if (pfcp_parse_header(data, &header) != 0) return -1;
    
    if (header.message_type != PFCP_SESSION_DELETION_RESPONSE) return -1;
    
    uint16_t offset = sizeof(pfcp_header_t);
    uint16_t ie_type, ie_length;
    const void *ie_value;
    
    while (offset < length) {
        if (pfcp_parse_ie(data, &offset, &ie_type, &ie_length, &ie_value) != 0) break;
        
        if (ie_type == PFCP_IE_CAUSE) {
            pfcp_cause_ie_t *cause_ie = (pfcp_cause_ie_t *)ie_value;
            *cause = cause_ie->cause_value;
            return 0;
        }
    }
    
    return -1;
}