#!/bin/bash

# Test script for the enhanced HTTPS server
# This script tests various scenarios for the Activate task

echo "=== 3GPP TS 103.221 Part 1 Activate Task Test Script ==="
echo

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Function to test a request
test_request() {
    local test_name="$1"
    local json_file="$2"
    local expected_status="$3"
    
    echo -e "${YELLOW}Testing: $test_name${NC}"
    echo "Request:"
    cat "$json_file" | jq . 2>/dev/null || cat "$json_file"
    echo
    echo "Response:"
    
    response=$(curl -k -s -X POST https://localhost:8443/ \
        -H "Content-Type: application/json" \
        -d @"$json_file" \
        --connect-timeout 5 \
        --max-time 10)
    
    if [ $? -eq 0 ]; then
        echo "$response" | jq . 2>/dev/null || echo "$response"
        echo -e "${GREEN}✓ Request completed successfully${NC}"
    else
        echo -e "${RED}✗ Request failed${NC}"
    fi
    echo "----------------------------------------"
    echo
}

# Check if server is running
echo "Checking if server is running..."
if ! curl -k -s https://localhost:8443/ --connect-timeout 2 >/dev/null 2>&1; then
    echo -e "${RED}Server is not running. Please start the server first.${NC}"
    echo "Run: make run"
    exit 1
fi

echo -e "${GREEN}Server is running. Starting tests...${NC}"
echo

# Test 1: Valid Activate request
test_request "Valid Activate Request" "test_activate.json" "success"

# Test 2: Invalid action
test_request "Invalid Action" "test_invalid.json" "error"

# Test 3: Missing UE field
echo -e "${YELLOW}Testing: Missing UE field${NC}"
echo "Request:"
echo '{"action":"Activate"}'
echo
echo "Response:"
response=$(curl -k -s -X POST https://localhost:8443/ \
    -H "Content-Type: application/json" \
    -d '{"action":"Activate"}' \
    --connect-timeout 5)
echo "$response" | jq . 2>/dev/null || echo "$response"
echo -e "${GREEN}✓ Request completed${NC}"
echo "----------------------------------------"
echo

# Test 4: Invalid JSON
echo -e "${YELLOW}Testing: Invalid JSON${NC}"
echo "Request:"
echo '{"ue":"UE123","action":"Activate"'
echo
echo "Response:"
response=$(curl -k -s -X POST https://localhost:8443/ \
    -H "Content-Type: application/json" \
    -d '{"ue":"UE123","action":"Activate"' \
    --connect-timeout 5)
echo "$response" | jq . 2>/dev/null || echo "$response"
echo -e "${GREEN}✓ Request completed${NC}"
echo "----------------------------------------"
echo

# Test 5: Activate with minimal fields
echo -e "${YELLOW}Testing: Activate with minimal fields${NC}"
echo "Request:"
echo '{"ue":"UE_MINIMAL","action":"Activate"}'
echo
echo "Response:"
response=$(curl -k -s -X POST https://localhost:8443/ \
    -H "Content-Type: application/json" \
    -d '{"ue":"UE_MINIMAL","action":"Activate"}' \
    --connect-timeout 5)
echo "$response" | jq . 2>/dev/null || echo "$response"
echo -e "${GREEN}✓ Request completed${NC}"
echo "----------------------------------------"
echo

echo -e "${GREEN}All tests completed!${NC}"