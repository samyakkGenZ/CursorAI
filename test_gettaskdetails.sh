#!/bin/bash

# Test script for GetTaskDetails functionality
# This script tests the GetTaskDetails endpoint with various scenarios

SERVER_URL="https://localhost:8443"
CURL_OPTS="-k -s"  # -k for self-signed cert, -s for silent

echo "=== Testing GetTaskDetails Endpoint ==="
echo

# Test 1: Valid GetTaskDetails request
echo "Test 1: Valid GetTaskDetails request"
curl $CURL_OPTS -X POST "$SERVER_URL/gettaskdetails" \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x12345678"}' | jq .
echo
echo

# Test 2: GetTaskDetails for non-existent task
echo "Test 2: GetTaskDetails for non-existent task"
curl $CURL_OPTS -X POST "$SERVER_URL/gettaskdetails" \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x99999999"}' | jq .
echo
echo

# Test 3: GetTaskDetails with missing xid
echo "Test 3: GetTaskDetails with missing xid"
curl $CURL_OPTS -X POST "$SERVER_URL/gettaskdetails" \
  -H "Content-Type: application/json" \
  -d '{}' | jq .
echo
echo

# Test 4: GetTaskDetails with invalid JSON
echo "Test 4: GetTaskDetails with invalid JSON"
curl $CURL_OPTS -X POST "$SERVER_URL/gettaskdetails" \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x12345678"' | jq .
echo
echo

# Test 5: GetTaskDetails for second sample task
echo "Test 5: GetTaskDetails for second sample task"
curl $CURL_OPTS -X POST "$SERVER_URL/gettaskdetails" \
  -H "Content-Type: application/json" \
  -d '{"xid": "0x87654321"}' | jq .
echo
echo

echo "=== Test Complete ==="