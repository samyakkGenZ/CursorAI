CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
LDFLAGS = -lmicrohttpd -lcjson -lssl -lcrypto

TARGET = server
SOURCE = server_with_gettaskdetails.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

clean:
	rm -f $(TARGET)

test: $(TARGET)
	./test_gettaskdetails.sh

# Generate self-signed certificate for testing
cert:
	openssl req -x509 -newkey rsa:4096 -keyout server.key -out server.crt -days 365 -nodes -subj "/C=US/ST=State/L=City/O=Organization/CN=localhost"

install-deps:
	@echo "Installing dependencies..."
	@echo "On Ubuntu/Debian: sudo apt-get install libmicrohttpd-dev libcjson-dev libssl-dev"
	@echo "On CentOS/RHEL: sudo yum install libmicrohttpd-devel cjson-devel openssl-devel"
	@echo "On macOS: brew install libmicrohttpd cjson openssl"

help:
	@echo "Available targets:"
	@echo "  all      - Build the server"
	@echo "  clean    - Remove built files"
	@echo "  test     - Run test script"
	@echo "  cert     - Generate self-signed certificate"
	@echo "  install-deps - Show dependency installation commands"
	@echo "  help     - Show this help"