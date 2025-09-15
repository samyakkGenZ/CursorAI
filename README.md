# SMF-UPF Communication with VPP UPF

This project implements the communication between Session Management Function (SMF) and User Plane Function (UPF) using the Packet Forwarding Control Protocol (PFCP) as specified in 3GPP TS 29.244. The implementation is designed to work with Vector Packet Processing (VPP) UPF.

## Protocol Overview

The communication between SMF and UPF uses:
- **Interface**: N4 interface
- **Protocol**: Packet Forwarding Control Protocol (PFCP)
- **Specification**: 3GPP TS 29.244
- **Transport**: UDP

## Features

- PFCP Association Setup/Release
- Session Establishment, Modification, and Deletion
- VPP UPF Integration
- Interactive and Automated Testing
- Thread-safe Session Management
- Comprehensive Error Handling

## Project Structure

```
.
├── pfcp_protocol.h          # PFCP protocol definitions and structures
├── pfcp_protocol.c          # PFCP message creation and parsing
├── vpp_upf_integration.h    # VPP UPF integration interface
├── vpp_upf_integration.c    # VPP UPF integration implementation
├── smf_upf_example.c        # Example application
├── Makefile                 # Build configuration
└── README.md               # This file
```

## Building the Project

### Prerequisites

- GCC compiler
- Make
- pthread library
- VPP UPF running on target system

### Install Dependencies (Ubuntu/Debian)

```bash
make install-deps
```

### Build the Project

```bash
make
```

### Build Options

- `make debug` - Build with debug symbols
- `make release` - Build optimized release version
- `make clean` - Clean build artifacts

## Running the Application

### Interactive Mode (Default)

```bash
./smf_upf_example
```

### Custom Configuration

```bash
./smf_upf_example -i 192.168.1.100 -p 8805 -n smf.example.com
```

### Automated Test Mode

```bash
./smf_upf_example -a
```

### Command Line Options

- `-i <ip>` - UPF IP address (default: 127.0.0.1)
- `-p <port>` - UPF port (default: 8805)
- `-n <node_id>` - Node ID for SMF (default: smf.example.com)
- `-a` - Run in automated test mode
- `-h` - Show help message

## VPP UPF Setup

### 1. Install VPP

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install vpp vpp-dev

# Or build from source
git clone https://github.com/FDio/vpp.git
cd vpp
make install-dep
make build
sudo make install
```

### 2. Configure VPP UPF

Create VPP configuration file `/etc/vpp/startup.conf`:

```bash
unix {
  log /var/log/vpp/vpp.log
  cli-listen /run/vpp/cli.sock
  gid vpp
}

dpdk {
  dev 0000:00:00.0
}

api-segment {
  gid vpp
}

socksvr {
  socket-name /run/vpp/api.sock
}
```

### 3. Start VPP

```bash
sudo systemctl start vpp
```

### 4. Configure UPF Plugin

```bash
# Connect to VPP CLI
sudo vppctl

# Enable UPF plugin
vpp# upf enable

# Configure UPF interfaces
vpp# upf pfcp endpoint add 192.168.1.100 8805

# Show UPF configuration
vpp# show upf pfcp endpoint
```

## Usage Examples

### 1. Basic Session Management

```c
#include "vpp_upf_integration.h"

int main() {
    vpp_upf_context_t ctx;
    
    // Initialize context
    vpp_upf_init(&ctx, "192.168.1.100", 8805);
    
    // Connect to UPF
    vpp_upf_connect(&ctx);
    
    // Setup association
    vpp_upf_association_setup(&ctx, "smf.example.com");
    
    // Establish session
    vpp_upf_session_establish(&ctx, 12345, "smf.example.com");
    
    // Modify session
    vpp_upf_session_modify(&ctx, 12345);
    
    // Delete session
    vpp_upf_session_delete(&ctx, 12345);
    
    // Cleanup
    vpp_upf_cleanup(&ctx);
    
    return 0;
}
```

### 2. Custom PFCP Message Creation

```c
#include "pfcp_protocol.h"

int main() {
    uint8_t buffer[4096];
    uint16_t length;
    
    // Create Association Setup Request
    pfcp_create_association_setup_request(buffer, &length, 
                                        "smf.example.com", 
                                        (uint32_t)time(NULL));
    
    // Send to UPF...
    
    return 0;
}
```

## PFCP Message Types Supported

- Association Setup Request/Response
- Association Release Request/Response
- Session Establishment Request/Response
- Session Modification Request/Response
- Session Deletion Request/Response
- Heartbeat Request/Response

## Information Elements Supported

- Node ID
- F-SEID (Fully Qualified Session Endpoint Identifier)
- Cause
- Recovery Time Stamp
- And more...

## Error Handling

The implementation includes comprehensive error handling for:
- Network communication errors
- PFCP message parsing errors
- Session management errors
- Memory allocation errors
- Thread synchronization errors

## Thread Safety

All session management operations are thread-safe using pthread mutexes. Multiple threads can safely:
- Create and delete sessions
- Modify session states
- Access session information

## Testing

### Interactive Testing

Run the application in interactive mode to manually test session operations:

```bash
./smf_upf_example
```

### Automated Testing

Run automated tests with predefined scenarios:

```bash
./smf_upf_example -a
```

### Unit Testing

You can create unit tests for individual components:

```c
// Test PFCP message creation
void test_pfcp_message_creation() {
    uint8_t buffer[4096];
    uint16_t length;
    
    assert(pfcp_create_association_setup_request(buffer, &length, 
                                               "test.com", 12345) == 0);
    assert(length > 0);
}
```

## Troubleshooting

### Common Issues

1. **Connection Refused**: Ensure VPP UPF is running and listening on the correct port
2. **PFCP Association Failed**: Check UPF configuration and network connectivity
3. **Session Operations Fail**: Verify UPF plugin is enabled and properly configured

### Debug Mode

Build and run in debug mode for detailed logging:

```bash
make debug
./smf_upf_example
```

### VPP Debug Commands

```bash
# Show UPF status
sudo vppctl show upf

# Show PFCP endpoints
sudo vppctl show upf pfcp endpoint

# Show UPF sessions
sudo vppctl show upf session
```

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests for new functionality
5. Submit a pull request

## License

This project is licensed under the MIT License - see the LICENSE file for details.

## References

- [3GPP TS 29.244](https://www.3gpp.org/dynareport/29244.htm) - Interface between Control Plane and User Plane
- [VPP Documentation](https://fd.io/docs/vpp/master/)
- [VPP UPF Plugin](https://github.com/FDio/vpp/tree/master/src/plugins/upf)