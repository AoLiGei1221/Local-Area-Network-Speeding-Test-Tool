#ifndef HELPER_H
#define HELPER_H

#include <stdio.h>
#include <arpa/inet.h>
#include <netinet/if_ether.h> // Include for struct arphdr

// Function declarations
void print_parsed_arguments(int num_of_packets, int size_of_packets, int interval_of_packets, const char *ip);
void print_arp_header_fields(const struct arphdr *arp_header);
void print_ip_address(const unsigned char *ip, int length);
void print_mac_address(const unsigned char *mac, int length);
void print_ARP_headers(struct arphdr *buf);

#endif // HELPER_H
