# GetTaskDetails Implementation for 3GPP TS 103.221 Part 1

This implementation adds `GetTaskDetails` functionality to the existing HTTPS server, following the 3GPP TS 103.221 part 1 specification.

## Overview

The `GetTaskDetails` endpoint allows clients to retrieve detailed information about a specific task identified by its XID (Transaction ID). This includes both task configuration details and current status information.

## API Endpoint

**POST** `/gettaskdetails`

### Request Format

```json
{
  "xid": "0x12345678"
}
```

### Response Format

#### Success Response
```json
{
  "RequestMessageType": "GetTaskDetails",
  "TaskDetails": {
    "xid": "0x12345678",
    "target_identifier": {
      "ipaddress": "192.168.1.100",
      "sessionidx": "0x1234567890ABCDEF",
      "gtputeid": "0x12345678"
    },
    "delivery_type": "X2_X3",
    "destination_identifiers": {
      "X2": "10.0.0.1",
      "X3": "10.0.0.2"
    },
    "creation_time": "2024-01-15T10:30:00Z",
    "last_activity": "2024-01-15T10:30:00Z"
  },
  "TaskStatus": {
    "provisioning_status": "ACTIVE",
    "last_intercept_time": "2024-01-15T10:30:00Z",
    "data_intercepted": 0,
    "last_modification_time": "2024-01-15T10:30:00Z",
    "modification_count": 0
  }
}
```

#### Error Response
```json
{
  "RequestMessageType": "GetTaskDetails",
  "ErrorInformation": {
    "ErrorCode": 1020,
    "Description": "Task not found"
  }
}
```

## Error Codes

- **1000**: Generic Error
- **1010**: Syntax Error (missing or invalid fields)
- **1020**: Task Not Found
- **1030**: Internal Error

## Implementation Details

### Data Structures

#### Task Details
```c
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
```

#### Task Status
```c
typedef struct {
    char provisioning_status[32];
    char last_intercept_time[64];
    unsigned long data_intercepted;
    char last_modification_time[64];
    unsigned int modification_count;
    char fault_list[512];
} task_status_t;
```

### Key Functions

1. **`handle_gettaskdetails()`**: Main handler for GetTaskDetails requests
2. **`validate_gettaskdetails_request()`**: Validates incoming request format
3. **`find_task_by_xid()`**: Locates task by XID in storage
4. **`create_task_details_json()`**: Creates TaskDetails JSON response
5. **`create_task_status_json()`**: Creates TaskStatus JSON response

## Building and Running

### Prerequisites

Install required dependencies:

```bash
# Ubuntu/Debian
sudo apt-get install libmicrohttpd-dev libcjson-dev libssl-dev

# CentOS/RHEL
sudo yum install libmicrohttpd-devel cjson-devel openssl-devel

# macOS
brew install libmicrohttpd cjson openssl
```

### Build

```bash
make all
```

### Generate Test Certificate

```bash
make cert
```

### Run Server

```bash
./server
```

## Testing

### Manual Testing

Use the provided test script:

```bash
./test_gettaskdetails.sh
```

### Example cURL Commands

```bash
# Test valid request
curl -k -X POST https://localhost:8443/gettaskdetails \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x12345678"}'

# Test non-existent task
curl -k -X POST https://localhost:8443/gettaskdetails \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x99999999"}'

# Test missing xid
curl -k -X POST https://localhost:8443/gettaskdetails \
  -H "Content-Type: application/json" \
  -d '{}'
```

## Sample Data

The implementation includes sample data for testing:

- **XID**: `0x12345678`
  - Target IP: `192.168.1.100`
  - Session IDX: `0x1234567890ABCDEF`
  - GTP-TEID: `0x12345678`
  - Delivery Type: `X2_X3`
  - X2 Destination: `10.0.0.1`
  - X3 Destination: `10.0.0.2`

- **XID**: `0x87654321`
  - Target IP: `192.168.1.101`
  - Session IDX: `0xFEDCBA0987654321`
  - GTP-TEID: `0x87654321`
  - Delivery Type: `X2`
  - X2 Destination: `10.0.0.3`
  - X3 Destination: `10.0.0.4`

## Security Considerations

1. **Input Validation**: All input is validated before processing
2. **Buffer Overflow Protection**: Uses `strncpy` with bounds checking
3. **Memory Management**: Proper cleanup of allocated memory
4. **HTTPS**: All communication encrypted with TLS

## Future Enhancements

1. **Database Integration**: Replace in-memory storage with persistent database
2. **Authentication**: Add client authentication mechanisms
3. **Logging**: Implement structured logging
4. **Rate Limiting**: Add request rate limiting
5. **Metrics**: Add performance monitoring

## Compliance

This implementation follows the 3GPP TS 103.221 part 1 specification for GetTaskDetails message format and response structure.