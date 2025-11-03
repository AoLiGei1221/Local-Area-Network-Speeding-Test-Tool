#ifndef NET_PROTOCOL_H
#define NET_PROTOCOL_H

#include <stdint.h>
#include <arpa/inet.h>
#include <string.h>

#define EthernetAddressLength 6
#define IpAddressLength 4

// define more global variable to be more clear
#define UCHAR  unsigned char
#define USHORT unsigned short
#define UINT   unsigned int

#ifndef IP_MAXPACKET
#define IP_MAXPACKET 65535
#endif

// Enumeration for IP protocols
enum ip_protocol {
    ip_protocol_icmp = 0x01,
    ip_protocol_tcp = 0x06,
    ip_protocol_udp = 0x11
};

// Enumeration for Ethernet types
// In Data Link Layer, Ethernet has different types indicate that higher-level protocols this frame should be delivered
enum ethernet_type {
    ethertype_arp = 0x0806,
    ethertype_ip = 0x0800
};

// Enumeration for ARP operation codes
enum arp_operation_code {
    arp_op_request = 0x0001,
    arp_op_reply = 0x0002,
};

// IP header structure
struct ip_header {
    UINT  ihl:4;         // Internet Header Length
    UINT  version:4;     // IPv4
    UCHAR  tos;                // Type of Service
    USHORT len;                // Total length of the packet (header + data)
    USHORT id;                 // Identification
    USHORT frag_offset;     // Fragment Offset (13 bits) - for fragmentation
    UCHAR  ttl;                // Time to Live
    UCHAR  protocol;           // Protocol (e.g., TCP is 6, ICMP is 1)
    USHORT checksum;           // Header Checksum
    UINT saddr;              // Source Address
    UINT daddr;              // Destination Address
} __attribute__((packed));

// ICMP Echo Request header structure
struct icmp_echo {
    UCHAR icmp_type;
    UCHAR icmp_code;
    USHORT icmp_checksum;
    USHORT identifier;
    USHORT sequence_number;
    UCHAR data[];
} __attribute__((packed));

struct icmp_header {
    UCHAR icmp_type;
    UCHAR icmp_code;
    USHORT icmp_sum;
} __attribute__((packed));

// ARP header structure
struct arp_header {
    USHORT hardware;
    USHORT protocol;
    UCHAR hlen;
    UCHAR plen;
    USHORT operation;
    UCHAR sha[EthernetAddressLength];
    UINT sip;
    UCHAR tha[EthernetAddressLength];
    UINT tip;
} __attribute__((packed));

// Ethernet header structure
struct eth_header {
    UCHAR destination[EthernetAddressLength];
    UCHAR source[EthernetAddressLength];
    USHORT type;
} __attribute__((packed));

// Function prototypes
USHORT cksum(const void *data, int len);
void create_ip_header(struct ip_header *header, uint32_t src_addr, uint32_t dest_addr, uint8_t protocol, uint16_t packet_len);
void create_icmp_echo_header(struct icmp_echo *header, int size);
void create_arp_header(struct arp_header *header, uint16_t operation, uint8_t *src_mac, uint32_t src_ip, uint8_t *dest_mac, uint32_t dest_ip);
void create_eth_header(struct eth_header *header, uint8_t *src_mac, uint8_t *dest_mac, uint16_t type);

#endif
