#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>

#define BUFFER_SIZE 1024  // Smaller buffer for Stop-and-Wait
#define TEST_ROUNDS 10    // Number of RTT measurements
#define CONVERSION 1000000

void initialize_socket(uint16_t src_port);
void connection(uint16_t dst_port, uint32_t dst_ip);
void stop_and_wait(uint32_t packet_size, uint64_t duration);
void print_result();

