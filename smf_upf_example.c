#include "vpp_upf_integration.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

// Global context for signal handling
static vpp_upf_context_t *g_ctx = NULL;

// Signal handler for graceful shutdown
void signal_handler(int sig) {
    printf("\nReceived signal %d, shutting down gracefully...\n", sig);
    if (g_ctx) {
        vpp_upf_cleanup(g_ctx);
        free(g_ctx);
        g_ctx = NULL;
    }
    exit(0);
}

// Print usage information
void print_usage(const char *program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -i <ip>      UPF IP address (default: 127.0.0.1)\n");
    printf("  -p <port>    UPF port (default: 8805)\n");
    printf("  -n <node_id> Node ID for SMF (default: smf.example.com)\n");
    printf("  -h           Show this help message\n");
    printf("\nExample:\n");
    printf("  %s -i 192.168.1.100 -p 8805 -n smf.example.com\n", program_name);
}

// Interactive session management
void interactive_session_management(vpp_upf_context_t *ctx) {
    char input[256];
    uint64_t seid;
    int choice;
    
    printf("\n=== Interactive Session Management ===\n");
    printf("1. Establish Session\n");
    printf("2. Modify Session\n");
    printf("3. Delete Session\n");
    printf("4. List Sessions\n");
    printf("5. Show Context Info\n");
    printf("6. Exit\n");
    
    while (1) {
        printf("\nEnter choice (1-6): ");
        if (fgets(input, sizeof(input), stdin) == NULL) break;
        
        choice = atoi(input);
        
        switch (choice) {
            case 1:
                printf("Enter Session ID (SEID): ");
                if (fgets(input, sizeof(input), stdin) == NULL) break;
                seid = strtoull(input, NULL, 10);
                if (seid == 0) {
                    printf("Invalid Session ID\n");
                    break;
                }
                
                if (vpp_upf_session_establish(ctx, seid, "smf.example.com") == 0) {
                    printf("Session %lu established successfully\n", seid);
                } else {
                    printf("Failed to establish session %lu\n", seid);
                }
                break;
                
            case 2:
                printf("Enter Session ID (SEID): ");
                if (fgets(input, sizeof(input), stdin) == NULL) break;
                seid = strtoull(input, NULL, 10);
                if (seid == 0) {
                    printf("Invalid Session ID\n");
                    break;
                }
                
                if (vpp_upf_session_modify(ctx, seid) == 0) {
                    printf("Session %lu modified successfully\n", seid);
                } else {
                    printf("Failed to modify session %lu\n", seid);
                }
                break;
                
            case 3:
                printf("Enter Session ID (SEID): ");
                if (fgets(input, sizeof(input), stdin) == NULL) break;
                seid = strtoull(input, NULL, 10);
                if (seid == 0) {
                    printf("Invalid Session ID\n");
                    break;
                }
                
                if (vpp_upf_session_delete(ctx, seid) == 0) {
                    printf("Session %lu deleted successfully\n", seid);
                } else {
                    printf("Failed to delete session %lu\n", seid);
                }
                break;
                
            case 4:
                printf("\nActive Sessions:\n");
                pthread_mutex_lock(&ctx->sessions_mutex);
                for (int i = 0; i < VPP_UPF_MAX_SESSIONS; i++) {
                    if (ctx->sessions[i].seid != 0) {
                        printf("Session %d:\n", i);
                        vpp_upf_print_session_info(&ctx->sessions[i]);
                        printf("\n");
                    }
                }
                pthread_mutex_unlock(&ctx->sessions_mutex);
                break;
                
            case 5:
                vpp_upf_print_context_info(ctx);
                break;
                
            case 6:
                printf("Exiting...\n");
                return;
                
            default:
                printf("Invalid choice. Please enter 1-6.\n");
                break;
        }
    }
}

// Automated test function
void run_automated_test(vpp_upf_context_t *ctx) {
    printf("\n=== Running Automated Test ===\n");
    
    // Test session IDs
    uint64_t test_seids[] = {12345, 67890, 11111};
    int num_tests = sizeof(test_seids) / sizeof(test_seids[0]);
    
    for (int i = 0; i < num_tests; i++) {
        uint64_t seid = test_seids[i];
        printf("\n--- Test %d: Session ID %lu ---\n", i + 1, seid);
        
        // Establish session
        printf("Establishing session...\n");
        if (vpp_upf_session_establish(ctx, seid, "smf.example.com") == 0) {
            printf("✓ Session established\n");
            
            // Modify session
            printf("Modifying session...\n");
            if (vpp_upf_session_modify(ctx, seid) == 0) {
                printf("✓ Session modified\n");
            } else {
                printf("✗ Session modification failed\n");
            }
            
            // Delete session
            printf("Deleting session...\n");
            if (vpp_upf_session_delete(ctx, seid) == 0) {
                printf("✓ Session deleted\n");
            } else {
                printf("✗ Session deletion failed\n");
            }
        } else {
            printf("✗ Session establishment failed\n");
        }
        
        // Wait between tests
        sleep(1);
    }
    
    printf("\n=== Automated Test Complete ===\n");
}

int main(int argc, char *argv[]) {
    char upf_ip[INET_ADDRSTRLEN] = "127.0.0.1";
    uint16_t upf_port = VPP_UPF_PFCP_PORT;
    char node_id[256] = "smf.example.com";
    int opt;
    bool interactive_mode = true;
    
    // Parse command line arguments
    while ((opt = getopt(argc, argv, "i:p:n:ah")) != -1) {
        switch (opt) {
            case 'i':
                strncpy(upf_ip, optarg, sizeof(upf_ip) - 1);
                upf_ip[sizeof(upf_ip) - 1] = '\0';
                break;
            case 'p':
                upf_port = (uint16_t)atoi(optarg);
                break;
            case 'n':
                strncpy(node_id, optarg, sizeof(node_id) - 1);
                node_id[sizeof(node_id) - 1] = '\0';
                break;
            case 'a':
                interactive_mode = false;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    printf("=== SMF-UPF Communication Example ===\n");
    printf("UPF IP: %s\n", upf_ip);
    printf("UPF Port: %d\n", upf_port);
    printf("Node ID: %s\n", node_id);
    printf("Mode: %s\n", interactive_mode ? "Interactive" : "Automated");
    
    // Allocate context
    g_ctx = malloc(sizeof(vpp_upf_context_t));
    if (!g_ctx) {
        printf("Failed to allocate memory for context\n");
        return 1;
    }
    
    // Setup signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Initialize VPP UPF context
    if (vpp_upf_init(g_ctx, upf_ip, upf_port) != 0) {
        printf("Failed to initialize VPP UPF context\n");
        free(g_ctx);
        return 1;
    }
    
    // Connect to VPP UPF
    if (vpp_upf_connect(g_ctx) != 0) {
        printf("Failed to connect to VPP UPF\n");
        vpp_upf_cleanup(g_ctx);
        free(g_ctx);
        return 1;
    }
    
    // Setup PFCP Association
    if (vpp_upf_association_setup(g_ctx, node_id) != 0) {
        printf("Failed to setup PFCP association\n");
        vpp_upf_cleanup(g_ctx);
        free(g_ctx);
        return 1;
    }
    
    // Run in interactive or automated mode
    if (interactive_mode) {
        interactive_session_management(g_ctx);
    } else {
        run_automated_test(g_ctx);
    }
    
    // Cleanup
    vpp_upf_association_release(g_ctx);
    vpp_upf_cleanup(g_ctx);
    free(g_ctx);
    
    printf("Program completed successfully\n");
    return 0;
}