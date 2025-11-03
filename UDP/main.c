#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include "udp_helpers.h"
#include <inttypes.h>
#include "libs/cJSON.h"
#include <getopt.h>
#include <errno.h>
#include <ncurses.h>

#define BUFFER_SIZE 65536
#define DEFAULT_PACKET_SIZE 1470
#define DEFAULT_RATE 10000000
#define DEFAULT_DURATION 10
#define DEFAULT_SRC_PORT 1234

pthread_mutex_t lock; // Mutex for thread synchronization
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int tcp_sockfd;

uint64_t packets_received;
uint64_t bytes_received;
uint64_t out_of_order_packets;
uint64_t packet_lost;
double jitter;
double packet_loss_percentage;

// UDP Parameters
uint16_t SRC_PORT = DEFAULT_SRC_PORT;
uint16_t DST_PORT = 0;
uint32_t DST_IP = INADDR_NONE;
uint32_t PKT_SIZE = DEFAULT_PACKET_SIZE;
int DURATION = DEFAULT_DURATION;
int RATE = DEFAULT_RATE;
uint16_t TCP_PORT = 5432;

int ready_to_send_udp = 0;
int stat_ready = 0;

void print_udp_test_summary(double bandwidth, uint64_t bytes_sent, uint64_t packets_sent) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    int row, col;
    getmaxyx(stdscr, row, col);

    // Print each line centered
    mvprintw(row / 2 - 5, (col - 20) / 2, "UDP Test Summary:");
    mvprintw(row / 2 - 3, (col - 40) / 2, "Bandwidth: %.2f bps", bandwidth);
    mvprintw(row / 2 - 2, (col - 40) / 2, "Packets Sent: %" PRId64, packets_sent);
    mvprintw(row / 2 - 1, (col - 40) / 2, "Bytes Sent: %" PRId64, bytes_sent);
    mvprintw(row / 2, (col - 40) / 2, "Packets Received: %" PRId64, packets_received);
    mvprintw(row / 2 + 1, (col - 40) / 2, "Bytes Received: %" PRId64, bytes_received);
    mvprintw(row / 2 + 2, (col - 40) / 2, "Packets Lost: %" PRId64, packet_lost);
    mvprintw(row / 2 + 3, (col - 40) / 2, "Packet Loss Percentage: %.2f%%", packet_loss_percentage);
    mvprintw(row / 2 + 4, (col - 40) / 2, "Jitter: %.2f ms", jitter);
    mvprintw(row / 2 + 5, (col - 40) / 2, "Out-of-Order Packets: %" PRId64, out_of_order_packets);

    // Print an exit message at the bottom
    mvprintw(row - 2, (col - 25) / 2, "Press any key to exit!");

    refresh();
    getch();

    endwin();
}

void initiate_tcp_connection(uint32_t dst_ip, uint16_t dst_port) {
    struct sockaddr_in server_addr;
    tcp_sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_sockfd < 0) {
        perror("Failed to create TCP socket");
        exit(EXIT_FAILURE);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(dst_port);
    server_addr.sin_addr.s_addr = dst_ip;

    if (connect(tcp_sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Failed to connect to server");
        exit(EXIT_FAILURE);
    }

    printf("TCP connection to server established successfully.\n");
}

void *tcp_control(){
    cJSON *json_params = cJSON_CreateObject();
    if (json_params == NULL) {
        fprintf(stderr, "Failed to create JSON object\n");
        int *error_code = malloc(sizeof(int));
        if (error_code) *error_code = ENOMEM; // Memory allocation failure
        return error_code;
    }

    // Add test parameters to the JSON object
    cJSON_AddNumberToObject(json_params, "duration", DURATION);
    cJSON_AddNumberToObject(json_params, "packet_size", PKT_SIZE);
    cJSON_AddNumberToObject(json_params, "dest_port", DST_PORT);

    char *json_string = cJSON_PrintUnformatted(json_params);
    if (json_string == NULL) {
        fprintf(stderr, "Failed to convert JSON to string\n");
        cJSON_Delete(json_params);
        int *error_code = malloc(sizeof(int));
        if (error_code) *error_code = EINVAL; // Invalid argument
        return error_code;
    }

    // send user's input to server
    ssize_t sent = send(tcp_sockfd, json_string, strlen(json_string), 0);
    if (sent < 0) {
        perror("Failed to send parameters to server");
        int *error_code = malloc(sizeof(int));
        if (error_code) *error_code = ECONNRESET; // Connection reset
        return error_code;
    } else {
        printf("Test parameters sent to server successfully.\n");
    }

    // Free JSON object and string memory
    cJSON_Delete(json_params);
    free(json_string);

    pthread_mutex_lock(&lock);
    ready_to_send_udp = 1;
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&lock);

    char buffer[2048];
    ssize_t len = recv(tcp_sockfd, buffer, sizeof(buffer) - 1, 0);
    if (len < 0) {
        perror("Failed to receive statistics from server");
        int *error_code = malloc(sizeof(int));
        if (error_code) *error_code = ECONNREFUSED; // Connection refused
        return error_code;
    } 
    else {
        buffer[len] = '\0';

        // Parse and print stats
        cJSON *json_stats = cJSON_Parse(buffer);
        if (json_stats == NULL) {
            fprintf(stderr, "Failed to parse JSON statistics\n");
            int *error_code = malloc(sizeof(int));
            if (error_code) *error_code = EBADMSG; // Bad message format
            return error_code;
        }

         // Extract fields from JSON
        cJSON *packets_received_p = cJSON_GetObjectItem(json_stats, "packets_received");
        cJSON *bytes_received_p = cJSON_GetObjectItem(json_stats, "bytes_received");
        cJSON *packet_lost_p = cJSON_GetObjectItem(json_stats, "packet_lost");
        cJSON *packet_loss_percentage_p = cJSON_GetObjectItem(json_stats, "packet_loss_percentage");
        cJSON *jitter_p = cJSON_GetObjectItem(json_stats, "jitter");
        cJSON *out_of_order_packets_p = cJSON_GetObjectItem(json_stats, "out_of_order_packets");

        pthread_mutex_lock(&lock);

        packets_received = packets_received_p->valueint;
        bytes_received = bytes_received_p->valueint;
        packet_lost = packet_lost_p->valueint;
        packet_loss_percentage = packet_loss_percentage_p->valuedouble;
        jitter = jitter_p->valuedouble;
        out_of_order_packets = out_of_order_packets_p->valueint;

        stat_ready = 1;

        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&lock);

        cJSON_Delete(json_stats);
    }
    return NULL;
}

int main(int argc, char **argv) {
    // ***************************** Parsing the arguments *************************** //

    int opt;
    int option_index = 0;
    // Struct for long options (flags)
    static struct option long_options[] = {
        {"packet-size", required_argument, 0, 'z'},
        {"rate", required_argument, 0, 'r'},
        {"duration", required_argument, 0, 't'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "s:d:p:z:r:t:", long_options, &option_index)) != -1) {
        switch (opt) {
            case 's':
                SRC_PORT = atoi(optarg);
                break;
            case 'd':
                DST_IP = inet_addr(optarg);
                if (DST_IP == INADDR_NONE) {
                    fprintf(stderr, "Invalid destination IP address format: %s\n", optarg);
                    exit(EXIT_FAILURE);
                }
                break;
            case 'p':
                DST_PORT = atoi(optarg);
                break;
            case 'z': // --packet-size
                PKT_SIZE = atoi(optarg);
                break;
            case 'r': // --rate
                RATE = atoi(optarg);
                break;
            case 't': // --duration
                DURATION = atoi(optarg);
                break;
            default:
                exit(EXIT_FAILURE);
        }
    }

    // Check if required arguments are set
    if (DST_PORT == 0 || DST_IP == INADDR_NONE) {
        exit(EXIT_FAILURE);
    }

    // ******************************************************************* //

    if (pthread_mutex_init(&lock, NULL) != 0) {
        perror("Mutex initialization failed");
        exit(EXIT_FAILURE);
    }

    initiate_udp_socket(SRC_PORT);

    // Connect to server by using TCP
    initiate_tcp_connection(DST_IP, TCP_PORT);

    // create a new thread
    pthread_t tcp_thread;
    if (pthread_create(&tcp_thread, NULL, tcp_control, &tcp_sockfd) != 0) {
        perror("Failed to create receiver thread");
        close(tcp_sockfd);
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&lock);
    while (!ready_to_send_udp) {
        pthread_cond_wait(&cond, &lock); // Wait until the condition is signaled
    }
    pthread_mutex_unlock(&lock);

    double bandwidth;
    uint64_t bytes_sent;
    uint64_t packets_sent;

    bandwidth = send_udp(DST_PORT, DST_IP, PKT_SIZE, DURATION, RATE, &bytes_sent, &packets_sent);

    if(bandwidth == -1.0){
        close(tcp_sockfd);
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&lock);
    while (!stat_ready) {
        pthread_cond_wait(&cond, &lock); // Wait until the condition is signaled
    }
    pthread_mutex_unlock(&lock);

    print_udp_test_summary(bandwidth, bytes_sent, packets_sent);

    close(tcp_sockfd);

    // Join the TCP thread
    pthread_join(tcp_thread, NULL);

    // Destroy the mutex
    pthread_mutex_destroy(&lock);

    return 0;
}
