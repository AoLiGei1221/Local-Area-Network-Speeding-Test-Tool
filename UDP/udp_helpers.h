#ifndef UDP_HELPERS_H
#define UDP_HELPERS_H

#include <stdint.h>
#include <arpa/inet.h>
#include <pthread.h>

// Global Variables
extern int udp_sockfd;

// Function Prototypes
void initiate_udp_socket(uint16_t src_port);
double send_udp(uint16_t dst_port, uint32_t dst_ip, uint32_t pkt_size, int duration, int rate, uint64_t *total_bytes_sent, uint64_t *total_packets_sent);

#endif // UDP_HELPERS_H
