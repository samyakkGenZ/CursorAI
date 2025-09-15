#!/bin/bash

# Test script for VPP UPF communication
# This script helps test the SMF-UPF communication

set -e

echo "=== VPP UPF Communication Test Script ==="

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if VPP is running
check_vpp() {
    print_status "Checking if VPP is running..."
    if systemctl is-active --quiet vpp; then
        print_status "VPP is running"
    else
        print_warning "VPP is not running. Starting VPP..."
        sudo systemctl start vpp
        sleep 2
        if systemctl is-active --quiet vpp; then
            print_status "VPP started successfully"
        else
            print_error "Failed to start VPP"
            exit 1
        fi
    fi
}

# Configure VPP UPF
configure_vpp_upf() {
    print_status "Configuring VPP UPF..."
    
    # Create VPP CLI script
    cat > /tmp/vpp_config.cli << EOF
upf enable
upf pfcp endpoint add 192.168.1.100 8805
show upf pfcp endpoint
EOF
    
    # Apply configuration
    sudo vppctl exec /tmp/vpp_config.cli
    
    print_status "VPP UPF configured"
}

# Build the project
build_project() {
    print_status "Building the project..."
    
    if make clean && make; then
        print_status "Project built successfully"
    else
        print_error "Failed to build project"
        exit 1
    fi
}

# Test basic connectivity
test_connectivity() {
    print_status "Testing basic connectivity..."
    
    # Test with localhost
    if ./smf_upf_example -i 127.0.0.1 -p 8805 -n smf.test.com -a; then
        print_status "Basic connectivity test passed"
    else
        print_warning "Basic connectivity test failed (this is expected if UPF is not configured)"
    fi
}

# Test with custom UPF IP
test_custom_upf() {
    print_status "Testing with custom UPF IP..."
    
    read -p "Enter UPF IP address (default: 192.168.1.100): " upf_ip
    upf_ip=${upf_ip:-192.168.1.100}
    
    read -p "Enter UPF port (default: 8805): " upf_port
    upf_port=${upf_port:-8805}
    
    print_status "Testing with UPF at $upf_ip:$upf_port"
    
    if ./smf_upf_example -i "$upf_ip" -p "$upf_port" -n smf.test.com -a; then
        print_status "Custom UPF test passed"
    else
        print_error "Custom UPF test failed"
    fi
}

# Interactive testing
interactive_test() {
    print_status "Starting interactive test..."
    
    read -p "Enter UPF IP address (default: 127.0.0.1): " upf_ip
    upf_ip=${upf_ip:-127.0.0.1}
    
    read -p "Enter UPF port (default: 8805): " upf_port
    upf_port=${upf_port:-8805}
    
    print_status "Starting interactive session with UPF at $upf_ip:$upf_port"
    ./smf_upf_example -i "$upf_ip" -p "$upf_port" -n smf.test.com
}

# Show VPP status
show_vpp_status() {
    print_status "VPP Status:"
    sudo systemctl status vpp --no-pager
    
    print_status "VPP UPF Configuration:"
    sudo vppctl show upf 2>/dev/null || print_warning "UPF plugin not enabled"
    
    print_status "VPP PFCP Endpoints:"
    sudo vppctl show upf pfcp endpoint 2>/dev/null || print_warning "No PFCP endpoints configured"
}

# Main menu
show_menu() {
    echo ""
    echo "=== Test Menu ==="
    echo "1. Check VPP status"
    echo "2. Configure VPP UPF"
    echo "3. Build project"
    echo "4. Test basic connectivity"
    echo "5. Test with custom UPF IP"
    echo "6. Interactive testing"
    echo "7. Show VPP status"
    echo "8. Exit"
    echo ""
}

# Main execution
main() {
    while true; do
        show_menu
        read -p "Select option (1-8): " choice
        
        case $choice in
            1)
                check_vpp
                ;;
            2)
                configure_vpp_upf
                ;;
            3)
                build_project
                ;;
            4)
                test_connectivity
                ;;
            5)
                test_custom_upf
                ;;
            6)
                interactive_test
                ;;
            7)
                show_vpp_status
                ;;
            8)
                print_status "Exiting..."
                exit 0
                ;;
            *)
                print_error "Invalid option. Please select 1-8."
                ;;
        esac
        
        echo ""
        read -p "Press Enter to continue..."
    done
}

# Check if running as root for VPP operations
if [[ $EUID -eq 0 ]]; then
    print_warning "Running as root. Some operations may not work correctly."
fi

# Run main function
main