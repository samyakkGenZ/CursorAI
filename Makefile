# Makefile for SMF-UPF Communication Example
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pthread -g -O2
LDFLAGS = -pthread

# Source files
PFCP_SOURCES = pfcp_protocol.c
VPP_SOURCES = vpp_upf_integration.c
EXAMPLE_SOURCES = smf_upf_example.c

# Object files
PFCP_OBJECTS = $(PFCP_SOURCES:.c=.o)
VPP_OBJECTS = $(VPP_SOURCES:.c=.o)
EXAMPLE_OBJECTS = $(EXAMPLE_SOURCES:.c=.o)

# Target executable
TARGET = smf_upf_example

# Default target
all: $(TARGET)

# Build the main executable
$(TARGET): $(PFCP_OBJECTS) $(VPP_OBJECTS) $(EXAMPLE_OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

# Compile PFCP protocol objects
pfcp_protocol.o: pfcp_protocol.c pfcp_protocol.h
	$(CC) $(CFLAGS) -c $< -o $@

# Compile VPP UPF integration objects
vpp_upf_integration.o: vpp_upf_integration.c vpp_upf_integration.h pfcp_protocol.h
	$(CC) $(CFLAGS) -c $< -o $@

# Compile example objects
smf_upf_example.o: smf_upf_example.c vpp_upf_integration.h
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(PFCP_OBJECTS) $(VPP_OBJECTS) $(EXAMPLE_OBJECTS) $(TARGET)

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install -y build-essential pkg-config libpthread-stubs0-dev

# Run the example with default settings
run: $(TARGET)
	./$(TARGET)

# Run the example with custom UPF IP
run-custom: $(TARGET)
	./$(TARGET) -i 192.168.1.100 -p 8805 -n smf.example.com

# Run automated test
test: $(TARGET)
	./$(TARGET) -a

# Debug build
debug: CFLAGS += -DDEBUG -g3
debug: $(TARGET)

# Release build
release: CFLAGS += -DNDEBUG -O3
release: clean $(TARGET)

# Help target
help:
	@echo "Available targets:"
	@echo "  all          - Build the executable (default)"
	@echo "  clean        - Remove build artifacts"
	@echo "  install-deps - Install build dependencies"
	@echo "  run          - Run with default settings"
	@echo "  run-custom   - Run with custom UPF IP"
	@echo "  test         - Run automated test"
	@echo "  debug        - Build debug version"
	@echo "  release      - Build optimized release version"
	@echo "  help         - Show this help message"

.PHONY: all clean install-deps run run-custom test debug release help