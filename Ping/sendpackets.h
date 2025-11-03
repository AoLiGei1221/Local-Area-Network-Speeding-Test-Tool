#ifndef SENDPACKETS_H
#define SENDPACKETS_H

#include <stdint.h>
#include <netinet/ether.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <linux/if_packet.h>
#include <net/ethernet.h> 
#include <netinet/ip_icmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <net/if.h>

#include "net_protocol.h"


// Constants for Ethernet and ARP
#define ETH_ALEN 6
#define ETH_P_IP 0x0800
#define ETH_P_ARP 0x0806

// Struct to hold interface details
typedef struct {
    char name[IFNAMSIZ];
    uint8_t mac[6];
    uint32_t ip;
} InterfaceDetails;

// Function prototypes
InterfaceDetails *get_active_interface_details();
void send_arp_packets(uint32_t target_ip);
int send_raw_icmp_packet(uint8_t *buffer, size_t buffer_size);
uint16_t send_ip_packet (struct arp_header *receive_arp_header, int size);

#endif // SENDPACKETS_H