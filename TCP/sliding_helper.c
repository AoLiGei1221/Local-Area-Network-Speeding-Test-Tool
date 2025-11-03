#include "sliding_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

// Global variables
int tcp_socket;                      // TCP socket
pthread_mutex_t queue_lock;          // Mutex for queue operations
pthread_cond_t queue_cond;           // Condition variable for queue synchronization
pthread_mutex_t byte_count_lock;          // Mutex for queue operations
pthread_cond_t byte_count_cond;           // Condition variable for queue synchronization
struct packet_queue recv_queue;      // Queue for received packets
struct ack_queue ack_queue;          // Queue for ACK packets
struct send_queue send_queue;        // Queue for packets to send
struct rtt_queue rtt_queue;   // Queue for RTT
struct bw_queue bw_queue;     // Queue for bandwidth
uint64_t TOTAL_BYTES_SENT = 0; // Total bytes sent during the test
uint32_t RWND = 65535; // Default 64 KB
uint64_t TIMEOUT = 3e9;  
uint32_t SEQNUM;
uint32_t PREV_MAX_ACK = 1;
uint64_t INPUT_TESTING_PERIOD;
uint64_t TESTING_PERIOD;
uint32_t LAST_GEN_SEQ_NUM = 0;
bool test_done = false;

// Function to initialize the TCP socket
void initialize_tcp_socket(uint16_t src_port) {
    struct sockaddr_in src_addr;

    // Create the socket
    tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_socket < 0) {
        perror("Failed to create TCP socket");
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

// Function to initialize queues and locks
void initialize_queues_and_locks() {
    // Initialize queues
    TAILQ_INIT(&recv_queue);
    TAILQ_INIT(&ack_queue);
    TAILQ_INIT(&send_queue);

    // Initialize RTT and Bandwidth queues
    TAILQ_INIT(&rtt_queue);
    TAILQ_INIT(&bw_queue);

    // Initialize mutex and condition variable
    if (pthread_mutex_init(&queue_lock, NULL) != 0) {
        perror("Failed to initialize queue mutex");
        exit(EXIT_FAILURE);
    }

    if (pthread_cond_init(&queue_cond, NULL) != 0) {
        perror("Failed to initialize queue condition variable");
        exit(EXIT_FAILURE);
    }

    if (pthread_mutex_init(&byte_count_lock, NULL) != 0) {
        perror("Failed to initialize byte count mutex");
        exit(EXIT_FAILURE);
    }

    if (pthread_cond_init(&byte_count_cond, NULL) != 0) {
        perror("Failed to initialize byte count condition variable");
        exit(EXIT_FAILURE);
    }
}

void establish_connection(uint16_t dst_port, uint32_t dst_ip) {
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

// Function to get the current time in nanoseconds
uint64_t get_current_time_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

// Add RTT entry
void update_rtt(uint64_t start_time, uint64_t end_time) {
    uint64_t rtt = end_time - start_time;
    if(rtt < 20*1e6){
        rtt_entry_t *entry = malloc(sizeof(rtt_entry_t));
        if (entry) {
            entry->rtt = rtt;
            TAILQ_INSERT_TAIL(&rtt_queue, entry, entries);
        }
    }
}

// Add Bandwidth entry
void update_bw(long double bandwidth) {
    bw_entry_t *entry = malloc(sizeof(bw_entry_t));
    if (entry) {
        entry->bandwidth = bandwidth;
        TAILQ_INSERT_TAIL(&bw_queue, entry, entries);
    }
}

void *packet_receiver(void *arg) {
    char buffer[1024];
    ssize_t bytes_received;
    uint32_t ack_num_received;

    while (1) {
        // Receive data from the socket
        bytes_received = recv(tcp_socket, buffer, 1024, 0);
        if (bytes_received <= 0) {
            if (bytes_received == 0) {
                printf("Connection closed by server.\n");
            } else {
                perror("Receive failed");
            }
            break; // Exit the thread
        }
        memcpy(&ack_num_received, buffer, sizeof(ack_num_received));
        ack_num_received = ntohl(ack_num_received);

        // Lock the queue and add the packet
        pthread_mutex_lock(&queue_lock);
        packet_entry_t *packet = malloc(sizeof(packet_entry_t));
        if (!packet) {
            perror("Failed to allocate memory for packet");
            pthread_mutex_unlock(&queue_lock);
            continue; // Skip this packet
        }

        packet->ack_num = (uint32_t)ack_num_received;
        TAILQ_INSERT_TAIL(&recv_queue, packet, entries);

        pthread_cond_signal(&queue_cond); // Signal that a new packet has been added
        pthread_mutex_unlock(&queue_lock);
        if(test_done){
            break;
        }
    }

    return NULL;
}

void *timeout_handler(void *arg) {
    uint64_t prev_time = get_current_time_ns();

    pthread_mutex_lock(&byte_count_lock);
    uint32_t prev_total_bytes = TOTAL_BYTES_SENT;
    pthread_mutex_unlock(&byte_count_lock);

    uint64_t current_time;
    ack_entry_t *entry;

    while (1) {
        pthread_mutex_lock(&queue_lock);
        current_time = get_current_time_ns();

        TAILQ_FOREACH(entry, &ack_queue, entries) {
            if (entry->timeout <= current_time) {
                pthread_cond_signal(&queue_cond); // Notify waiting threads
            }
        }

        // Bandwidth calculation every second
        current_time = get_current_time_ns();
        if (current_time - prev_time >= 1e9) {
            pthread_mutex_lock(&byte_count_lock);
            uint32_t bytes_sent = TOTAL_BYTES_SENT - prev_total_bytes; // Calculate bytes sent in the last second
            long double bandwidth = 8.0 * bytes_sent / 1000.0; // Convert to Kbits/s

            update_bw(bandwidth); // Add to bandwidth queue

            prev_total_bytes = TOTAL_BYTES_SENT; // Update the last byte count
            prev_time = current_time;  // Update the timestamp
            pthread_mutex_unlock(&byte_count_lock);
        }

        pthread_mutex_unlock(&queue_lock);
        if(test_done){
            break;
        }
    }
    return NULL;
}

void init_send_packets(uint32_t *seq_num, uint32_t num_packets) {
    for (uint32_t i = 0; i < num_packets; i++) {
        // Allocate memory for the send entry
        send_entry_t *send_entry = malloc(sizeof(send_entry_t));
        if (!send_entry) {
            perror("Failed to allocate memory for send_entry");
            continue; // Skip if allocation fails
        }

        // Set up the packet data
        send_entry->seq_num = (*seq_num)++;
        send_entry->length = PKT_SIZE;
        send_entry->retransmitted = false;

        TAILQ_INSERT_TAIL(&send_queue, send_entry, entries);
        LAST_GEN_SEQ_NUM++;
    }
}

uint32_t get_max_ack(uint32_t current_max_ack) {
    packet_entry_t *entry;
    uint32_t max_ack = current_max_ack;
    TAILQ_FOREACH(entry, &recv_queue, entries) {
        uint32_t ack = entry->ack_num; // Extract ACK number
        if(max_ack < ack){
            max_ack = ack;
        }
    }
    return max_ack;
}

void process_ack_queue(uint32_t max_ack, uint32_t *unack_bytes, uint64_t current_time) {
    ack_entry_t *entry, *temp;
    TAILQ_FOREACH_SAFE(entry, &ack_queue, entries, temp) {
        if (entry->seq_num < max_ack) {
            // Update unacknowledged bytes
            if (*unack_bytes >= entry->length) {
                *unack_bytes -= entry->length;
            } else {
                *unack_bytes = 0; // Handle edge case
            }

            update_rtt(entry->sent_time, current_time);

            pthread_mutex_lock(&byte_count_lock);
            TOTAL_BYTES_SENT = TOTAL_BYTES_SENT + PKT_SIZE;
            pthread_mutex_unlock(&byte_count_lock);

            // Remove the entry from the ack_queue
            TAILQ_REMOVE(&ack_queue, entry, entries);
            free(entry); // Free memory for the entry
        }
    }
}

void fast_retransmit(uint32_t max_ack, uint32_t *unack_bytes) {
    ack_entry_t *ack_entry = NULL;
    packet_entry_t *recv_entry = NULL;

    if (!TAILQ_EMPTY (&ack_queue))
    {
      ack_entry = TAILQ_FIRST (&ack_queue);
    }

    while (!TAILQ_EMPTY (&recv_queue))
    {
      recv_entry = TAILQ_FIRST (&recv_queue);
      uint32_t recv_ack = recv_entry->ack_num;

      if (ack_entry && max_ack == ack_entry->seq_num && recv_ack == max_ack)
        {
          ack_entry->repeated_ack++;
        }

      TAILQ_REMOVE (&recv_queue, recv_entry, entries);
      free (recv_entry);
    }

    if (ack_entry && ack_entry->repeated_ack >= 3)
    {
      send_entry_t *send_entry;
      send_entry = (send_entry_t *)calloc (1, sizeof (send_entry_t));
      send_entry->length = ack_entry->length;
      send_entry->seq_num = ack_entry->seq_num;
      send_entry->retransmitted = true;
      TAILQ_INSERT_HEAD (&send_queue, send_entry, entries);

    // Update unacknowledged bytes
    if (*unack_bytes >= ack_entry->length) {
        *unack_bytes -= ack_entry->length;
    } else {
        *unack_bytes = 0; // Handle edge case
    }

      TAILQ_REMOVE (&ack_queue, ack_entry, entries);
      free (ack_entry);
    }
}

void timeout_retransmit(uint32_t *unack_bytes, uint64_t current_time) {
    ack_entry_t *ack_entry = NULL;
    ack_entry_t *temp = NULL;

    TAILQ_FOREACH_SAFE(ack_entry, &ack_queue, entries, temp) {
        if (ack_entry->timeout <= current_time) {

            // Retransmit the packet
            send_entry_t *send_entry = (send_entry_t *)calloc(1, sizeof(send_entry_t));
            if (!send_entry) {
                perror("Failed to allocate memory for send_entry");
                continue; // Skip this packet
            }
            send_entry->seq_num = ack_entry->seq_num;
            send_entry->length = ack_entry->length;
            send_entry->retransmitted = true;
            // send_entry->sent_time = get_current_time_ns(); // Update send time
            TAILQ_INSERT_HEAD(&send_queue, send_entry, entries);

            // Update unacknowledged bytes
            if (*unack_bytes >= ack_entry->length) {
                *unack_bytes -= ack_entry->length;
            } else {
                *unack_bytes = 0; // Handle edge case
            }

            // Remove the timed-out entry from the ack_queue
            TAILQ_REMOVE(&ack_queue, ack_entry, entries);
            free(ack_entry);
        }
    }
}

void clear_queues() {
    ack_entry_t *ack_entry, *ack_temp;
    TAILQ_FOREACH_SAFE(ack_entry, &ack_queue, entries, ack_temp) {
        TAILQ_REMOVE(&ack_queue, ack_entry, entries);
        free(ack_entry);
    }

    send_entry_t *send_entry, *send_temp;
    TAILQ_FOREACH_SAFE(send_entry, &send_queue, entries, send_temp) {
        TAILQ_REMOVE(&send_queue, send_entry, entries);
        free(send_entry);
    }

    packet_entry_t *recv_entry, *recv_temp;
    TAILQ_FOREACH_SAFE(recv_entry, &recv_queue, entries, recv_temp) {
        TAILQ_REMOVE(&recv_queue, recv_entry, entries);
        free(recv_entry);
    }
}

// Cleanup function
void cleanup() {
    // Close the socket
    clear_queues();
    shutdown(tcp_socket, SHUT_RDWR);
    close(tcp_socket);

    // Destroy mutex and condition variable
    pthread_mutex_destroy(&queue_lock);
    pthread_cond_destroy(&queue_cond);
}

void sliding_window_test(uint32_t window_size_packet) {
    uint32_t max_ack = get_max_ack(PREV_MAX_ACK);      // Highest acknowledged sequence number
    uint32_t window_size_bytes = window_size_packet * PKT_SIZE; // Window size in bytes
    uint32_t unack_bytes = 0;     // Bytes sent but not yet acknowledged
    uint32_t last_gen_seq_num = LAST_GEN_SEQ_NUM;

    uint64_t end_time = get_current_time_ns() + TESTING_PERIOD; // End time
    send_entry_t *send_entry = NULL;
    init_send_packets(&last_gen_seq_num, 2 * (RWND / PKT_SIZE));

    while (get_current_time_ns() <= end_time) {
        pthread_mutex_lock(&queue_lock);
        uint64_t current_time = get_current_time_ns();
        // Wait if CWND is full
        if (unack_bytes + PKT_SIZE > window_size_bytes) {
            pthread_cond_wait(&queue_cond, &queue_lock);
        }

        // Process ACKs
        max_ack = get_max_ack(max_ack); // Update MAX_ACK
        process_ack_queue(max_ack, &unack_bytes, current_time);

        fast_retransmit(max_ack, &unack_bytes);

        timeout_retransmit(&unack_bytes, current_time);

        while (unack_bytes + PKT_SIZE <= window_size_bytes)
        {
          send_entry = TAILQ_FIRST (&send_queue);
          if (!send_entry) {
            last_gen_seq_num = LAST_GEN_SEQ_NUM;
            init_send_packets(&last_gen_seq_num, 2 * (RWND / PKT_SIZE));
            send_entry = TAILQ_FIRST (&send_queue);
          }
          char *packet = malloc(PKT_SIZE);
          if (!packet) {
            perror("Failed to allocate packet memory");
            continue; // Skip this packet
          }
          memset(packet, 0, PKT_SIZE); // Zero out the packet buffer

          uint32_t send_seq_num = htonl(send_entry->seq_num);
          memcpy(packet, &send_seq_num, sizeof(send_seq_num));
          ssize_t sent = send(tcp_socket, packet, PKT_SIZE, 0);
          if (sent < 0) {
            perror("Failed to send packet");
            free(packet);
            continue; // Skip this packet but keep it in the send queue
          }

          send_entry->sent_time = get_current_time_ns(); // Update sent time
          unack_bytes += PKT_SIZE;

          // Move the entry to the ACK queue for tracking
          ack_entry_t *ack_entry = (ack_entry_t *)calloc(1, sizeof(ack_entry_t));
          if (!ack_entry) {
            perror("Failed to allocate memory for ack_entry");
            free(packet);
            continue; // Skip adding this entry to ack_queue
           }
           ack_entry->seq_num = send_entry->seq_num;
           ack_entry->length = send_entry->length;
           ack_entry->timeout = send_entry->sent_time + TIMEOUT;
           ack_entry->retransmitted = send_entry->retransmitted;
           ack_entry->sent_time = send_entry->sent_time;
           TAILQ_INSERT_TAIL(&ack_queue, ack_entry, entries);

           TAILQ_REMOVE(&send_queue, send_entry, entries);
           free(send_entry);

           // Clean up
           free(packet);
        }
        PREV_MAX_ACK = get_max_ack(max_ack);
        pthread_mutex_unlock(&queue_lock);
    }
    
}

void optimize_window_size() {
    printf("\n***** FINDING OPTIMAL WINDOW\n");
    long double best_band = 0;
    int best_band_size = 1;
    SEQNUM = 1;

    /* Runs the sliding window algorithm until we see a decrease in performance */
    for (int i = 1; i < RWND / PKT_SIZE; i += 5) {
        printf("\n***** INCREASING WINDOW TO: %u bytes\n", i * PKT_SIZE);
        TESTING_PERIOD = 3e9; // 3 seconds in nanoseconds
        sliding_window_test(i);

        // Calculate bandwidth and clean up bw_queue
        bw_entry_t *bw_entry = NULL;
        long double bw = 0;
        int bandwidth_count = 0;

        pthread_mutex_lock(&queue_lock);

        while (!TAILQ_EMPTY(&bw_queue)) {
            bw_entry = TAILQ_FIRST(&bw_queue);
            bw += bw_entry->bandwidth;
            bandwidth_count++;
            TAILQ_REMOVE(&bw_queue, bw_entry, entries);
            free(bw_entry);
        }

        // Clean up RTT queue
        rtt_entry_t *rtt_entry = NULL;
        while (!TAILQ_EMPTY(&rtt_queue)) {
            rtt_entry = TAILQ_FIRST(&rtt_queue);
            TAILQ_REMOVE(&rtt_queue, rtt_entry, entries);
            free(rtt_entry);
        }
        pthread_mutex_unlock(&queue_lock);

        // Calculate average bandwidth
        if (bandwidth_count > 0) {
            bw /= bandwidth_count;
        } else {
            printf("No bandwidth records available.\n");
            break;
        }

        // Stop if performance drops
        if (best_band != 0 && best_band > bw) {
            printf("Performance dropped. Stopping further tests.\n");
            break;
        }

        // Update best_band and best_band_size if performance improves
        if (bw > best_band) {
            best_band = bw;
            best_band_size = i;
        }
    }
    printf("\n***** BEST BANDWIDTH: %Lf Kbps\n", best_band);
    printf("\n***** RUNNING FINAL TEST WITH WINDOW SIZE: %u packets\n", best_band_size);

    // Run the final test with the optimal window size
    TESTING_PERIOD = INPUT_TESTING_PERIOD; // 5 seconds in nanoseconds
    sliding_window_test(best_band_size);
    test_done = true;
}

void final_result(){
    printf("\n***** TEST RESULTS *****\n");

    // Calculate RTT stats and write entries to file for graphing
    rtt_entry_t *rtt_entry = NULL;
    int rtt_count = 1;
    long double rtt_avg = 0;
    long double rtt_max = 0;
    long double rtt_min = 1e12; // Set high for finding the minimum

    pthread_mutex_lock(&queue_lock);

    TAILQ_FOREACH(rtt_entry, &rtt_queue, entries) {
        long double rtt_ms = (long double)rtt_entry->rtt / 1e6; // Convert nanoseconds to milliseconds
        rtt_avg += rtt_ms;
        rtt_max = rtt_max > rtt_ms ? rtt_max : rtt_ms;
        rtt_min = rtt_min < rtt_ms ? rtt_min : rtt_ms;

        rtt_count++;
    }

    rtt_avg = (rtt_count > 1) ? rtt_avg / (rtt_count - 1) : 0; // Avoid division by zero

    pthread_mutex_unlock(&queue_lock);

    // Calculate bandwidth stats
    bw_entry_t *bw_entry = NULL;
    long double bw_avg = 0;
    int bw_count = 0;

    pthread_mutex_lock(&queue_lock);

    TAILQ_FOREACH(bw_entry, &bw_queue, entries) {
        bw_avg += bw_entry->bandwidth; // Bandwidth is already in Kbits/s
        bw_count++;
    }

    bw_avg = (bw_count > 0) ? bw_avg / bw_count : 0; // Avoid division by zero

    pthread_mutex_unlock(&queue_lock);

    // Print results
    printf("***** \n");
    printf("***** Average RTT: %Lf ms\n", rtt_avg);
    printf("***** Maximum RTT: %Lf ms\n", rtt_max);
    printf("***** Minimum RTT: %Lf ms\n", rtt_min);
    printf("***** Average Bandwidth: %Lf Kbps\n", bw_avg);
    printf("***** \n");
    printf("**************************\n");
}




