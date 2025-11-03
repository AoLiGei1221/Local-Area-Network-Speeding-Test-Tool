#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <inttypes.h>

#include "udp_helpers.h"

int udp_sockfd;

void initiate_udp_socket(uint16_t src_port) { 
    // only send UDP packet
    udp_sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    
    // check
    if (udp_sockfd < 0) {
        perror("Failed to create UDP socket");
        exit(EXIT_FAILURE);
    }

    // Set up source address information
    struct sockaddr_in src_addr;
    memset(&src_addr, 0, sizeof(src_addr));
    src_addr.sin_family = AF_INET; // Address family
    src_addr.sin_port = htons(src_port); // Source port
    src_addr.sin_addr.s_addr = INADDR_ANY; // Source IP address

    // Bind the socket to the source address
    if (bind(udp_sockfd, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
        perror("Failed to bind UDP socket to source address");
        close(udp_sockfd);
        exit(EXIT_FAILURE);
    }

    printf("UDP Socket initialized successfully.\n");
}

double send_udp(uint16_t dst_port, uint32_t dst_ip, uint32_t pkt_size, int duration, int rate, uint64_t *total_bytes_sent, uint64_t *total_packets_sent) {
    struct sockaddr_in server_addr; // This structure holds the address information of the server.
    memset(&server_addr, 0, sizeof(server_addr)); // Initializes server_addr with zeros.
    server_addr.sin_family = AF_INET; // Sets the address family to IPv4 (AF_INET).
    server_addr.sin_port = htons(dst_port); // Converts the destination port from host byte order to network byte order using htons().
    server_addr.sin_addr.s_addr = dst_ip;

    char *packet = malloc(pkt_size); // Allocates memory for the packet with size pkt_size.
    if (!packet) {
        perror("Failed to allocate packet memory");
        close(udp_sockfd);
        return -1.0;
    }
    memset(packet, 0, pkt_size); // Fill packet with arbitrary data

    uint32_t sequence_number = 1; // Start with sequence number 1

    uint64_t bytes_sent = 0; // initialized to track the total number of bytes sent
    uint64_t packets_sent = 0; // initialized to track the total number of packets sent

    struct timespec start_time, end_time; // Declares variables to hold timestamps.
    clock_gettime(CLOCK_MONOTONIC, &start_time); // Gets the current monotonic time to mark the start of the packet sending

    printf("ready to send UDP packets at start time %ld\n", start_time.tv_sec);
    printf("Packet sent to port %u\n", ntohs(server_addr.sin_port));

    while (1) { // The loop continuously sends packets until the elapsed time exceeds the specified duration.

        clock_gettime(CLOCK_MONOTONIC, &end_time); // Gets the current time to calculate elapsed time.
        double elapsed_time = (end_time.tv_sec - start_time.tv_sec) +
                              (end_time.tv_nsec - start_time.tv_nsec) / 1e9; // Calculates the time difference between start_time and end_time in seconds.

        if (elapsed_time > duration) { // If elapsed_time exceeds duration, the loop breaks.
            printf("Test Finishing\n");
            fflush(stdout);
            break;
        }

        // Add sequence number to the packet
        uint32_t seq_num_net_order = htonl(sequence_number);
        memcpy(packet, &seq_num_net_order, sizeof(seq_num_net_order));

        struct timespec send_time;
        clock_gettime(CLOCK_MONOTONIC, &send_time);
        memcpy(packet + sizeof(seq_num_net_order), &send_time, sizeof(send_time));

        ssize_t sent = sendto(udp_sockfd, packet, pkt_size, 0,
                              (struct sockaddr *)&server_addr, sizeof(server_addr));
        if (sent < 0) {
            perror("Failed to send UDP packet");
            continue;
        }

        bytes_sent += sent;
        packets_sent++;
        sequence_number++;

        // usleep(1000000 / rate);

        double bits_per_second = (bytes_sent * 8) / elapsed_time;
        // printf("bandwidth:%.2f", bits_per_second);
        int64_t missing_rate = (int64_t)rate - (int64_t)bits_per_second;

        if (missing_rate < 0) {
            // Calculate sleep time to throttle sending rate
            int64_t delta_bits = ((int64_t)bytes_sent * 8) - (elapsed_time * rate);
            int64_t time_to_sleep_ns = (delta_bits * 1e9) / rate;

            if (time_to_sleep_ns > 0) {
                struct timespec sleep_time;
                sleep_time.tv_sec = time_to_sleep_ns / 1e9;
                sleep_time.tv_nsec = time_to_sleep_ns % (int64_t)1e9;

                nanosleep(&sleep_time, NULL);
                // printf("missing_rate:%.2ld", missing_rate);
            }
        }
    }

    // Set the output parameters
    *total_bytes_sent = bytes_sent;
    *total_packets_sent = packets_sent;

    free(packet);
    close(udp_sockfd);
    return ((double) bytes_sent * 8) / (double) duration;
}


