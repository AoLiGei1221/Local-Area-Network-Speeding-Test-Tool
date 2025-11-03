#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

#include "stop_wait_helper.h"
#include "sliding_helper.h"
#include "libs/cJSON.h"

int tcp_socket; // TCP socket

void initialize_socket(uint16_t src_port) {
    struct sockaddr_in src_addr;
    struct timeval timeout;

    // Create the socket
    tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_socket < 0) {
        perror("Failed to create TCP socket");
        exit(EXIT_FAILURE);
    }

    timeout.tv_sec = 3;  // 3-second timeout
    timeout.tv_usec = 0; // No additional microseconds
    if (setsockopt(tcp_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("setsockopt failed");
        close(tcp_socket);
        exit(EXIT_FAILURE);
    }

    // Bind the socket to the source port
    memset(&src_addr, 0, sizeof(src_addr));
    src_addr.sin_family = AF_INET;
    src_addr.sin_port = htons(src_port);
    src_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(tcp_socket, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
        perror("Failed to bind TCP socket");
        close(tcp_socket);
        exit(EXIT_FAILURE);
    }
}

void connection(uint16_t dst_port, uint32_t dst_ip) {
    struct sockaddr_in server_addr;

    // Configure server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(dst_port);
    server_addr.sin_addr.s_addr = dst_ip;

    // Connect to the server
    if (connect(tcp_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to connect to the server");
        exit(EXIT_FAILURE);
    }
    printf("Connected to the server at %s:%d\n", inet_ntoa(*(struct in_addr *)&dst_ip), dst_port);
}

void print_result(){
    FILE *fp;

    // Open RTT file for writing
    fp = fopen("tcprtt_saw.txt", "w");
    if (!fp) {
        perror("Failed to open tcprtt_saw.txt for writing");
        return;
    }

    // Calculate RTT stats and write entries to file for graphing
    rtt_entry_t *rtt_entry = NULL;
    int rtt_count = 1;
    long double rtt_avg = 0;
    long double rtt_max = 0;
    long double rtt_min = 1e12; // Set high for finding the minimum

    TAILQ_FOREACH(rtt_entry, &rtt_queue, entries) {
        long double rtt_ms = (long double)rtt_entry->rtt / 1e3; // Convert microseconds to milliseconds
        rtt_avg += rtt_ms;
        rtt_max = rtt_max > rtt_ms ? rtt_max : rtt_ms;
        rtt_min = rtt_min < rtt_ms ? rtt_min : rtt_ms;

        // Write RTT data to the file
        fprintf(fp, "%d %Lf\n", rtt_count, rtt_ms);
        rtt_count++;
    }

    rtt_avg = (rtt_count > 1) ? rtt_avg / (rtt_count - 1) : 0; // Avoid division by zero

    fclose(fp); // Close the RTT file

    // Print results;
    printf("\n***** TEST RESULTS *****\n");
    printf("***** Average RTT: %Lf ms\n", rtt_avg);
    printf("***** Maximum RTT: %Lf ms\n", rtt_max);
    printf("***** Minimum RTT: %Lf ms\n", rtt_min);
    // printf("***** Optimal Window Size: %.2f bytes\n", optimal_window);
    printf("*******************************\n");

    while (!TAILQ_EMPTY(&rtt_queue)) {
        rtt_entry_t *entry = TAILQ_FIRST(&rtt_queue);
        TAILQ_REMOVE(&rtt_queue, entry, entries);
        free(entry);
    }
}

void stop_and_wait(uint32_t packet_size, uint64_t duration) {
    TAILQ_INIT(&rtt_queue);
    uint32_t sequence_number = 1;
    char *packet = malloc(packet_size);
    char buffer[1024];
    ssize_t bytes_received;
    struct timeval start, end, curr;
    gettimeofday(&start, NULL);
    uint64_t start_time = (uint64_t)(start.tv_sec * CONVERSION) + start.tv_usec;
    uint64_t duration_time = duration * CONVERSION;
    uint64_t test_end_time = start_time + duration_time;

    uint64_t current_time = start_time;

    while (current_time <= test_end_time) {
        int retries = 0;
        int max_retries = 5;

        gettimeofday(&start, NULL);  // Get current time
        while (retries < max_retries) {

            memset(packet, 0, PKT_SIZE); // Zero out the packet buffer

            uint32_t seq_num_net_order = htonl(sequence_number);
            memcpy(packet, &seq_num_net_order, sizeof(seq_num_net_order));
            ssize_t sent = send(tcp_socket, packet, packet_size, 0);
            if (sent < 0) {
                perror("Failed to send packet");
                retries++;
                continue; // Retry sending
            }

            // Wait for ACK
            uint32_t ack_seq_num;
            bytes_received = recv(tcp_socket, buffer, 1024, 0);

            if (bytes_received > 0) {
                memcpy(&ack_seq_num, buffer, sizeof(ack_seq_num));
                ack_seq_num = ntohl(ack_seq_num);
            
                if (ack_seq_num == sequence_number + 1) {
                    gettimeofday(&end, NULL);  // Get current time
                    uint64_t each_rtt = (end.tv_sec - start.tv_sec) * CONVERSION + (end.tv_usec - start.tv_usec);
                    if (each_rtt < 20*1000){
                        rtt_entry_t *entry = malloc(sizeof(rtt_entry_t));
                        if (entry) {
                            entry->rtt = each_rtt;
                            TAILQ_INSERT_TAIL(&rtt_queue, entry, entries);
                        }
                    }
                    break;
                } else {
                    printf("Sequence mismatch: Expected %u, got %u. Retransmitting...\n", sequence_number, ack_seq_num);
                    retries++;
                }
            } else if (bytes_received == 0) {
                // Connection closed by the server
                printf("Server closed the connection.\n");
                close(tcp_socket);
                printf("Error during stop-and-wait.\n");
                exit(EXIT_FAILURE);
            } else {
                // Timeout or error
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    retries++;
                } else {
                    perror("recv failed");
                    close(tcp_socket);
                    printf("Error during stop-and-wait.\n");
                    exit(EXIT_FAILURE);
                }
            }
        }
        if (retries == max_retries) {
            printf("Max retries reached for packet %d. Exiting.\n", sequence_number);
            break;
        }

        // Increment sequence number for the next packet
        sequence_number++;
        gettimeofday(&curr, NULL);
        current_time = (uint64_t)(curr.tv_sec * CONVERSION) + curr.tv_usec;
    }

    print_result();
    free(packet);
}