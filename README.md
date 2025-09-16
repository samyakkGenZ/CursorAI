# 3GPP TS 103.221 Part 1 Compliant HTTPS Server

This enhanced HTTPS server implements support for the **Activate task** according to 3GPP TS 103.221 Part 1 specifications.

## Features

- **Activate Task Support**: Full implementation of UE activation as per 3GPP TS 103.221 Part 1
- **JSON Request/Response**: RESTful API with JSON payloads
- **Comprehensive Error Handling**: Detailed error codes and messages
- **Logging**: Structured logging for debugging and monitoring
- **CORS Support**: Cross-origin resource sharing enabled
- **TLS/SSL**: Secure HTTPS communication
- **Input Validation**: Robust validation of incoming requests

## Dependencies

- libmicrohttpd (for HTTP server functionality)
- libcjson (for JSON parsing)
- OpenSSL (for TLS/SSL support)

## Installation

### Ubuntu/Debian
```bash
make install-deps
```

### CentOS/RHEL/Fedora
```bash
make install-deps-rpm
```

## Compilation

```bash
make
```

## Generate SSL Certificate

```bash
make cert
```

## Running the Server

```bash
make run
```

The server will start on port 8443 with HTTPS enabled.

## API Usage

### Activate Task Request

**Endpoint**: `POST https://localhost:8443/`

**Content-Type**: `application/json`

**Request Format**:
```json
{
  "ue": "UE123456789",
  "action": "Activate",
  "imsi": "123456789012345",
  "msisdn": "+1234567890",
  "imei": "123456789012345",
  "activationType": "immediate"
}
```

**Required Fields**:
- `ue`: UE identifier (string)
- `action`: Must be "Activate" (string)

**Optional Fields**:
- `imsi`: International Mobile Subscriber Identity
- `msisdn`: Mobile Station International Subscriber Directory Number
- `imei`: International Mobile Equipment Identity
- `activationType`: Type of activation (e.g., "immediate", "scheduled")

### Response Format

**Success Response**:
```json
{
  "status": "success",
  "ue": "UE123456789",
  "action": "Activate",
  "activationTime": 1703123456,
  "result": "activated",
  "imsi": "123456789012345",
  "msisdn": "+1234567890",
  "imei": "123456789012345",
  "activationType": "immediate"
}
```

**Error Response**:
```json
{
  "status": "error",
  "code": 2,
  "message": "Missing or invalid 'ue' field"
}
```

### Error Codes

| Code | Description |
|------|-------------|
| 0 | Success |
| 1 | Invalid JSON format |
| 2 | Missing or invalid required fields |
| 3 | Unsupported action |
| 4 | Activation failed |
| 5 | Internal server error |

## Testing

Run the comprehensive test suite:

```bash
make test
```

Or run the detailed test script:

```bash
./test_script.sh
```

## Example Usage with curl

```bash
# Test Activate request
curl -k -X POST https://localhost:8443/ \
  -H "Content-Type: application/json" \
  -d '{"ue":"UE123456","action":"Activate","imsi":"123456789012345"}'

# Test with all optional fields
curl -k -X POST https://localhost:8443/ \
  -H "Content-Type: application/json" \
  -d @test_activate.json
```

## 3GPP TS 103.221 Part 1 Compliance

This implementation follows the 3GPP TS 103.221 Part 1 specification for:

- UE activation procedures
- Message format and structure
- Error handling and response codes
- Required and optional parameters
- Response timing and status reporting

## Security Considerations

- Uses TLS/SSL for secure communication
- Validates all input parameters
- Implements proper error handling to prevent information leakage
- Uses secure memory management practices

## Logging

The server provides structured logging with timestamps:
- INFO: General operational messages
- DEBUG: Detailed debugging information
- ERROR: Error conditions and failures

## Development

To modify or extend the server:

1. Edit `enhanced_server.c`
2. Recompile with `make`
3. Test with `make test`

## License

This implementation is provided as an example for 3GPP TS 103.221 Part 1 compliance.