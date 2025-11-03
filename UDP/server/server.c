#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/udp.h>
#include <netinet/ip.h>
#include <inttypes.h>
#include <time.h>
#include <pthread.h>
#include <errno.h> 
#include "../libs/cJSON.h"

#define TCP_PORT 5432
#define BUFFER_SIZE 65536
#define MAX_CLIENTS 5

typedef struct {
    int client_sockfd;
    int udp_port;
    int duration;
    int packet_size;
} client_params_t;

typedef struct {
    uint64_t packets_received;
    uint64_t bytes_received;
    uint64_t out_of_order_packets;
    uint64_t lost_packet;
    double jitter;
    uint32_t highest_sequence_number;
} udp_stats_t;

void udp_test(client_params_t *params, udp_stats_t *stats){
    // Create UDP socket
    int udp_sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_sockfd < 0) {
        perror("Failed to create UDP socket");
        close(params->client_sockfd);
        free(params);
        pthread_exit(NULL);
    }

    struct sockaddr_in udp_server_addr;
    udp_server_addr.sin_family = AF_INET;
    udp_server_addr.sin_addr.s_addr = INADDR_ANY;
    udp_server_addr.sin_port = htons(params->udp_port);

    if (bind(udp_sockfd, (struct sockaddr *)&udp_server_addr, sizeof(udp_server_addr)) < 0) {
        perror("Failed to bind UDP socket");
        close(udp_sockfd);
        close(params->client_sockfd);
        free(params);
        pthread_exit(NULL);
    }

    printf("UDP Server listening on port %d for client.\n", params->udp_port);

    // Set a timeout for recvfrom() to periodically check if duration has been reached
    struct timeval timeout;
    timeout.tv_sec = 3;  // 3 second timeout
    timeout.tv_usec = 0;
    if (setsockopt(udp_sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Failed to set socket receive timeout");
    }

    // Start listening for UDP packets
    char buffer[BUFFER_SIZE];
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    struct timespec start_time, current_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    uint32_t expected_sequence = 1;
    double jitter = 0.0;
    double prev_transit = 0.0;

    while (1) {
        clock_gettime(CLOCK_MONOTONIC, &current_time);
        double elapsed_time = (current_time.tv_sec - start_time.tv_sec) +
                              (current_time.tv_nsec - start_time.tv_nsec) / 1e9;
        if (elapsed_time > params->duration) {
            printf("finished receiving packets");
            fflush(stdout);
            break; // Stop listening after the specified duration
        }

        ssize_t len = recvfrom(udp_sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&client_addr, &addr_len);

        if (len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Timeout occurred, continue to next iteration to recheck the time
                continue;
            } else {
                perror("recvfrom failed");
                break; // Exit the loop if there is an error other than a timeout
            }
        }

        if (len < sizeof(uint32_t) + sizeof(struct timespec)) {
            fprintf(stderr, "Received packet too short\n");
            continue;
        }

        if (len > 0) {
            stats->packets_received++;
            stats->bytes_received += len;
            // printf("receieved %ld packets", stats->packets_received);
            // fflush(stdout);

            uint32_t received_sequence;
            memcpy(&received_sequence, buffer, sizeof(received_sequence));
            received_sequence = ntohl(received_sequence);

            struct timespec sent_time;
            memcpy(&sent_time, buffer + sizeof(received_sequence), sizeof(sent_time));

            double arrival_time = current_time.tv_sec + (current_time.tv_nsec / 1e9);
            double send_time_sec = sent_time.tv_sec + (sent_time.tv_nsec / 1e9);
            double transit = arrival_time - send_time_sec;

            if (stats->packets_received > 1) {
                double d = transit - prev_transit;
                if (stats->packets_received % 100 == 0) {
                    // printf("d: %f\n", d);
                    // printf("Arrival Time: %f, Send Time: %f, Transit: %f\n", arrival_time, send_time_sec, transit);
                }
                if (d < 0) d = -d;
                jitter += (d - jitter) / 16.0; // Exponential moving average as per RFC 1889
            }

            prev_transit = transit;

            // Update highest sequence number
            if (received_sequence > stats->highest_sequence_number) {
                stats->highest_sequence_number = received_sequence;
            }

            // Check if the packet is out of order or lost
            if (received_sequence >= expected_sequence) {
                if (received_sequence > expected_sequence){
                    stats->lost_packet += received_sequence - expected_sequence;
                }
                expected_sequence = received_sequence + 1;
            }
            else{
                stats->out_of_order_packets++;
                if (stats->lost_packet > 0){
                    stats->lost_packet--;
                }
            }
        }
    }
    stats->jitter = jitter * 1000;


    printf("UDP Server: Received %" PRIu64 " packets, %" PRIu64 " bytes\n",
           stats->packets_received, stats->bytes_received);
    fflush(stdout);

    close(udp_sockfd);
}

void* handle_client(void* arg) {
    client_params_t *params = (client_params_t *)arg;
    udp_stats_t stats = {0};
    udp_test(params, &stats);

    uint64_t total_packets = stats.highest_sequence_number;
    double packet_loss_percentage = 0.0;
    if (total_packets > 0) {
        packet_loss_percentage = (double)stats.lost_packet / total_packets * 100.0;
    }

    // Send statistics back to the client
    cJSON *json_stats = cJSON_CreateObject();
    if (json_stats == NULL) {
        fprintf(stderr, "Failed to create JSON object for stats\n");
        close(params->client_sockfd);
        free(params);
        pthread_exit(NULL);
    }

    cJSON_AddNumberToObject(json_stats, "packets_received", stats.packets_received);
    cJSON_AddNumberToObject(json_stats, "bytes_received", stats.bytes_received);
    cJSON_AddNumberToObject(json_stats, "packet_lost", stats.lost_packet);
    cJSON_AddNumberToObject(json_stats, "packet_loss_percentage", packet_loss_percentage);
    cJSON_AddNumberToObject(json_stats, "jitter", stats.jitter);
    cJSON_AddNumberToObject(json_stats, "out_of_order_packets", stats.out_of_order_packets);

    char *json_string = cJSON_PrintUnformatted(json_stats);
    if (json_string != NULL) {
        send(params->client_sockfd, json_string, strlen(json_string), 0);
        free(json_string);
    }

    cJSON_Delete(json_stats);
    close(params->client_sockfd);
    free(params);
    pthread_exit(NULL);
}

int main(){
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    int tcp_sockfd;
    char buffer[1024];

     // Create TCP server socket
    tcp_sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_sockfd < 0) {
        perror("Failed to create TCP socket");
        exit(EXIT_FAILURE);
    }

    // Set up the server address for binding
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(TCP_PORT);

    // Bind the socket to the specified port
    if (bind(tcp_sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to bind TCP socket");
        close(tcp_sockfd);
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    if (listen(tcp_sockfd, MAX_CLIENTS) < 0) {
        perror("Failed to listen on TCP socket");
        close(tcp_sockfd);
        exit(EXIT_FAILURE);
    }

    printf("TCP Server listening on port %d...\n", TCP_PORT);

    while (1) {
        int client_sockfd = accept(tcp_sockfd, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_sockfd < 0) {
            perror("Failed to accept client connection");
            continue;
        }

        printf("Accepted connection from client.\n");

        // Read parameters from the client
        int len = recv(client_sockfd, buffer, sizeof(buffer), 0);
        if (len <= 0) {
            perror("Failed to receive parameters from client");
            close(client_sockfd);
            continue;
        }

        buffer[len] = '\0';
        printf("Received test parameters from client: %s\n", buffer);

        // Parse JSON parameters from client
        cJSON *json_params = cJSON_Parse(buffer);
        if (json_params == NULL) {
            fprintf(stderr, "Failed to parse JSON\n");
            close(client_sockfd);
            continue;
        }

        cJSON *duration = cJSON_GetObjectItem(json_params, "duration");
        cJSON *packet_size = cJSON_GetObjectItem(json_params, "packet_size");
        cJSON *udp_port = cJSON_GetObjectItem(json_params, "dest_port");

        // Validate JSON fields
        if (!cJSON_IsNumber(duration) || !cJSON_IsNumber(packet_size) || !cJSON_IsNumber(udp_port)) {
            fprintf(stderr, "Invalid JSON format\n");
            cJSON_Delete(json_params);
            close(client_sockfd);
            continue;
        }

        // Populate client parameters struct
        client_params_t *params = malloc(sizeof(client_params_t));
        params->client_sockfd = client_sockfd;
        params->duration = duration->valueint;
        params->packet_size = packet_size->valueint;
        params->udp_port = udp_port->valueint;

        cJSON_Delete(json_params);

        // Create a new thread for each client to handle TCP and UDP
        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, handle_client, (void *)params) != 0) {
            perror("Failed to create client thread");
            free(params);
            close(client_sockfd);
            continue;
        }

        // Detach thread to free resources automatically when it finishes
        pthread_detach(client_thread);
    }

}