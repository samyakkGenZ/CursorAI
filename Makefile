CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
LDFLAGS = -lmicrohttpd -lcjson -lssl -lcrypto

TARGET = enhanced_server
SOURCE = enhanced_server.c

# Default target
all: $(TARGET)

# Build the enhanced server
$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

# Clean build artifacts
clean:
	rm -f $(TARGET)

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install -y libmicrohttpd-dev libcjson-dev libssl-dev

# Install dependencies (CentOS/RHEL/Fedora)
install-deps-rpm:
	sudo yum install -y libmicrohttpd-devel cjson-devel openssl-devel
	# or for newer versions:
	# sudo dnf install -y libmicrohttpd-devel cjson-devel openssl-devel

# Generate self-signed certificate for testing
cert:
	openssl req -x509 -newkey rsa:4096 -keyout server.key -out server.crt -days 365 -nodes -subj "/C=US/ST=State/L=City/O=Organization/CN=localhost"

# Run the server (requires certificate files)
run: $(TARGET) cert
	./$(TARGET)

# Test the server with sample requests
test: $(TARGET) cert
	@echo "Starting server in background..."
	@./$(TARGET) &
	@SERVER_PID=$$!; \
	sleep 2; \
	echo "Testing Activate request..."; \
	curl -k -X POST https://localhost:8443/ \
		-H "Content-Type: application/json" \
		-d '{"ue":"UE123456","action":"Activate","imsi":"123456789012345","msisdn":"+1234567890","imei":"123456789012345","activationType":"immediate"}' \
		--connect-timeout 5; \
	echo ""; \
	echo "Testing invalid action..."; \
	curl -k -X POST https://localhost:8443/ \
		-H "Content-Type: application/json" \
		-d '{"ue":"UE123456","action":"InvalidAction"}' \
		--connect-timeout 5; \
	echo ""; \
	echo "Testing invalid JSON..."; \
	curl -k -X POST https://localhost:8443/ \
		-H "Content-Type: application/json" \
		-d '{"ue":"UE123456","action":"Activate"' \
		--connect-timeout 5; \
	echo ""; \
	kill $$SERVER_PID 2>/dev/null || true

.PHONY: all clean install-deps install-deps-rpm cert run test