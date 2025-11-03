#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/if_ether.h>
#include <netinet/ip.h>
#include <linux/if_packet.h>
#include <pthread.h>
#include <stdbool.h>
#include <netdb.h>
#include <math.h>
#include <signal.h> // Required for sig_atomic_t

#include "net_protocol.h"
#include "sendpackets.h"
#include "helper.h"

#define OUTPUT_FILE "ping_record.txt"

// ICMP linked list
typedef struct icmp_struct {
    uint16_t identifier;
    struct timeval start; // Change to timeval
    struct icmp_struct *next;
} icmp_list;

// Stats struct to store useful information
typedef struct {
    double min;
    double max;
    double sum;
    double sum_of_squares; // To calculate variance and standard deviation
    int count;
} Stats;

icmp_list *head = NULL;
pthread_mutex_t mutex;
struct arp_header* receive_arp_header;


volatile sig_atomic_t terminate = 0; // Global termination flag


// create a new icmp
icmp_list *create_node(uint16_t id, struct timeval start) {
    icmp_list *new_node = NULL;
    new_node = malloc(sizeof(icmp_list));
    if(!new_node)
        return NULL;
    new_node -> identifier = id;
    new_node -> start = start;
    new_node -> next = NULL;
    return new_node;
}

void print_icmp_list(icmp_list *head) {
    icmp_list *current = head;

    printf("ICMP List:\n");
    if (!current) {
        printf("List is empty.\n");
        return;
    }

    while (current != NULL) {
        printf("Identifier: %hu, Start Time: %ld.%06ld\n",
               current->identifier,
               (long)current->start.tv_sec,
               (long)current->start.tv_usec);
        current = current->next;
    }
}

// Insert at head of the linked list
void insert_at_head(uint16_t id) {
    struct timeval te;
    gettimeofday(&te, NULL);
    icmp_list *new_node = create_node(id, te);
    if (new_node != NULL) {
        new_node -> next = head;
        head = new_node;
    }
}

// delete them
void deleteList(icmp_list *curr) {
    if (curr == NULL) {
        return;
    }
    deleteList(curr->next);
    free(curr);
}

// Function to initialize the stats struct
void init_stats(Stats *stats, double first_value) {
    stats->min = first_value;
    stats->max = first_value;
    stats->sum = first_value;
    stats->sum_of_squares = first_value * first_value; // Initialize sum of squares
    stats->count = 1;
}

// Function to update statistics with a new value
void update_stats(Stats *stats, double value) {
    if (value < stats->min) stats->min = value;
    if (value > stats->max) stats->max = value;
    stats->sum += value;
    stats->sum_of_squares += value * value; // Add squared value to sum_of_squares
    stats->count++;
}

// Function to calculate and display statistics
void display_stats(const Stats *stats) {
    if (stats->count > 0) {
        double average = stats->sum / stats->count;
        double variance = (stats->sum_of_squares / stats->count) - (average * average);
        double std_dev = sqrt(variance);

        // Improved output formatting
        printf("\n--- Statistics Summary ---\n");
        printf("Total Count         : %d\n", stats->count);
        printf("Minimum Value       : %.3f\n", stats->min);
        printf("Maximum Value       : %.3f\n", stats->max);
        printf("Average (Mean)      : %.3f\n", average);
        printf("Variance            : %.3f\n", variance);
        printf("Standard Deviation  : %.3f\n", std_dev);
        printf("--------------------------\n");
    } else {
        printf("\nNo valid data to compute statistics.\n");
    }
}

double timediff(struct timeval *start, struct timeval *end) {
    long seconds = end->tv_sec - start->tv_sec;
    long microseconds = end->tv_usec - start->tv_usec;
    if (microseconds < 0) {
        seconds -= 1;
        microseconds += 1000000;
    }
    return seconds * 1000.0 + microseconds / 1000.0;
}

void handle_arp_packet(const unsigned char *buffer) {
    printf("ARP Packet Received!\n");
    pthread_mutex_lock(&mutex);
    memcpy(receive_arp_header, buffer + sizeof(struct ethhdr), sizeof(struct arp_header));
    pthread_mutex_unlock(&mutex);
}

// Go over the linked list, if find same id, return the head, else return NULL
icmp_list *check_list(struct icmp_echo *receive_icmp_header, icmp_list *head){
    if(head == NULL) return NULL;
    if(receive_icmp_header->identifier == head->identifier) return head;
    return(check_list(receive_icmp_header, head->next));
}

void *receive_icmp_packets(void *arg) {
    int sock_fd = *(int *)arg;
    unsigned char *buffer = malloc(IP_MAXPACKET + 1);
    if (!buffer) {
        perror("Failed to allocate buffer");
        return NULL;
    }

    memset(buffer, 0, IP_MAXPACKET + 1);
    struct sockaddr_ll sock_addr;
    socklen_t sock_addr_len = sizeof(sock_addr);

    int packet_counter = 0;

    FILE *fileReader = fopen(OUTPUT_FILE, "w");
    if (!fileReader) return NULL;
    fclose(fileReader);

    while (!terminate) {
        int buflen = recvfrom(sock_fd, buffer, IP_MAXPACKET + 1, 0, (struct sockaddr *)&sock_addr, &sock_addr_len);
        if (buflen < 0) {
            perror("Error in recvfrom for ICMP");
            break;
        }

        // Skip outgoing packets
        if (sock_addr.sll_pkttype == PACKET_OUTGOING)
            continue;

        struct ethhdr *eth_header = (struct ethhdr *)buffer;
        if (ntohs(eth_header->h_proto) == ETH_P_IP) {
            struct iphdr *ip_header = (struct iphdr *)(buffer + sizeof(struct ethhdr));
            if (ip_header->protocol == IPPROTO_ICMP) {
                printf("ICMP Packet Received!\n");
                fileReader = fopen(OUTPUT_FILE, "a");
                pthread_mutex_lock(&mutex);
                struct icmp_echo *receive_icmp_header = (struct icmp_echo *)(buffer + sizeof(struct ethhdr) + sizeof(struct iphdr));
                icmp_list *temp_node = check_list(receive_icmp_header, head);

                if (!temp_node) {
                    pthread_mutex_unlock(&mutex);
                    break;
                }

                // get current time
                struct timeval end;
                gettimeofday(&end, NULL);

                // get the difference (i.e RTT)
                double diff = timediff(&temp_node->start, &end);
                pthread_mutex_unlock(&mutex);

                fprintf(fileReader, "%d %f\n", packet_counter++, diff);
                fclose(fileReader);
            }
        }
    }

    free(buffer);
    return NULL;
}


void *receive_arp_packets(void *arg) {
    int sock_fd = *(int *)arg;
    unsigned char *buffer = malloc(IP_MAXPACKET + 1);
    if (!buffer) {
        perror("Failed to allocate buffer");
        return NULL;
    }

    memset(buffer, 0, IP_MAXPACKET + 1);
    struct sockaddr_ll sock_addr;
    socklen_t sock_addr_len = sizeof(sock_addr);

    for (;;) {
        int buflen = recvfrom(sock_fd, buffer, IP_MAXPACKET + 1, 0, (struct sockaddr *)&sock_addr, &sock_addr_len);
        if (buflen < 0) {
            perror("Error in recvfrom for ARP");
            break;
        }

        // Skip outgoing packets
        if (sock_addr.sll_pkttype == PACKET_OUTGOING)
            continue;

        struct ethhdr *eth_header = (struct ethhdr *)buffer;
        if (ntohs(eth_header->h_proto) == ETH_P_ARP) {
            handle_arp_packet(buffer);
            break;
        }
    }

    free(buffer);
    return NULL;
}



int main(int argc, char **argv) {
    // initialize the mutex
    if(pthread_mutex_init(&mutex, NULL) != 0) {
        exit(1);
    }

    // --------------------------- variable  ---------------------------
    int num_of_packets = 1, size_of_packets = 0, interval_of_packets = 1;
    const char *ip = NULL;
    int sock_fd;
    pthread_t icmp_thread, arp_thread;
    // pthread_t thread_id;

    // -----------------------------------------------------------------
    
    for (int i = 1; i < argc; i++) {
        if (strstr(argv[i], "--packets_num=") != NULL || strstr(argv[i], "-n=") != NULL) {
            num_of_packets = strtol(strchr(argv[i], '=') + 1, NULL, 10);
            continue;
        } else if (strstr(argv[i], "--packets_size=") != NULL || strstr(argv[i], "-s=") != NULL) {
            size_of_packets = strtol(strchr(argv[i], '=') + 1, NULL, 10);
            if (size_of_packets > 400) size_of_packets = 400;
            continue;
        }  else if (strstr(argv[i], "--packets_interval=") != NULL || strstr(argv[i], "-i=") != NULL) {
            interval_of_packets = strtol(strchr(argv[i], '=') + 1, NULL, 10);
            continue;
        }  else if (strstr(argv[i], "--ip=") != NULL) {
            ip = argv[i] + 5;
            continue;
        }
    }

    // Validate the IP argument
    if(ip == NULL || strlen(ip) == 0) {
        printf("LAN Test Tool MUST need IP address\n");
        return -1;
    }

    // print arguments out for debug
    print_parsed_arguments(num_of_packets, size_of_packets, interval_of_packets, ip);

    // check socket
    sock_fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if(sock_fd == -1) {
        printf("socket() error \n");
        exit(1);
    } else {
        printf("%s\n", "socket is success");
    }

    // // create a thread to receive packet with parameter sock_fd
    // int pthread_success = pthread_create(&thread_id, NULL, receive_packet, &sock_fd);
    // if(pthread_success != 0) {
    //     perror("Thread creation failed");
    //     exit(EXIT_FAILURE);
    // } else {
    //     printf("%s\n", "pthread is success");
    // }

    uint32_t destIP = inet_addr(ip);
    if (destIP == INADDR_NONE) {
        printf("Error: Invalid IP address '%s'\n", ip);
        close(sock_fd);
        return -1;
    } else {
        printf("Destination IP Address  =>   %s\n", inet_ntoa(*(struct in_addr *)&destIP));
    }

    // Create two threads for ARP receiver and ICMP receiver, respectively
    if (pthread_create(&icmp_thread, NULL, receive_icmp_packets, &sock_fd) != 0) {
        perror("Failed to create ICMP thread");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&arp_thread, NULL, receive_arp_packets, &sock_fd) != 0) {
        perror("Failed to create ARP thread");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    receive_arp_header = malloc(sizeof(struct arp_header));
    if (!receive_arp_header) {
        perror("Memory allocation for receive_arp_header failed");
        pthread_cancel(icmp_thread);
        pthread_cancel(arp_thread);
        close(sock_fd);
        exit(1);
    }

    // send the arp packets
    send_arp_packets(destIP);
    sleep(2);

    for(int i = 0; i < num_of_packets; i++) {
        pthread_mutex_lock(&mutex);
        uint16_t identiferr = send_ip_packet(receive_arp_header, size_of_packets);

        insert_at_head(identiferr);
        pthread_mutex_unlock(&mutex); 
        sleep(interval_of_packets);
    }

    terminate = 1;

    // Clean up
    pthread_join(icmp_thread, NULL);
    pthread_join(arp_thread, NULL);
    pthread_mutex_destroy(&mutex);
    deleteList(head);
    free(receive_arp_header);
    close(sock_fd);

    // Analyze the min, max, etc by reading the OUTPUT_FILE
    FILE *file = fopen(OUTPUT_FILE, "r");
    if (!file) {
        perror("Failed to open file");
        return EXIT_FAILURE;
    }

    double first_value;
    if (fscanf(file, "%*d %lf", &first_value) != 1) {
        printf("File is empty or contains invalid data.\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    Stats stats;
    init_stats(&stats, first_value);

    double value;
    while (fscanf(file, "%*d %lf", &value) == 1) {
        update_stats(&stats, value);
    }

    fclose(file);
    display_stats(&stats);

    return 0;
}