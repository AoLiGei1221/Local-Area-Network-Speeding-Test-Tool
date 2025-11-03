#include "helper.h"
#include <netinet/if_ether.h>

// Function implementations
void print_parsed_arguments(int num_of_packets, int size_of_packets, int interval_of_packets, const char *ip) {
    printf("========================================\n");
    printf("===          Parsed Arguments        ===\n");
    printf("========================================\n");
    printf("Parsed packet number: %d\n", num_of_packets);
    printf("Parsed packet size: %d\n", size_of_packets);
    printf("Parsed packet interval: %d\n", interval_of_packets);
    printf("Parsed IP address: %s\n", ip ? ip : "Not provided");
    printf("========================================\n");
}

void print_mac_address(const unsigned char *mac, int length) {
    for (int i = 0; i < length; i++) {
        printf("%02X", mac[i]);
        if (i < length - 1) printf(":");
    }
    printf("\n");
}

void print_ip_address(const unsigned char *ip, int length) {
    for (int i = 0; i < length; i++) {
        printf("%d", ip[i]);
        if (i < length - 1) printf(".");
    }
    printf("\n");
}

void print_arp_header_fields(const struct arphdr *arp_header) {
    printf("\t|-Hardware type: %d\n", ntohs(arp_header->ar_hrd));
    printf("\t|-Protocol type: %d\n", ntohs(arp_header->ar_pro));
    printf("\t|-Hardware size: %d\n", arp_header->ar_hln);
    printf("\t|-Protocol size: %d\n", arp_header->ar_pln);
    printf("\t|-Opcode: %d\n", ntohs(arp_header->ar_op));
}

void print_ARP_headers(struct arphdr *buf) {
    struct arphdr *arp_header = buf;

    printf("Here is ARP Header :)\n");
    print_arp_header_fields(arp_header);

    unsigned char *sender_mac = (unsigned char *)(arp_header + 1);
    unsigned char *sender_ip = sender_mac + arp_header->ar_hln;
    unsigned char *target_mac = sender_ip + arp_header->ar_pln;
    unsigned char *target_ip = target_mac + arp_header->ar_hln;

    // Printing Sender MAC address
    printf("\t|-Sender MAC: ");
    print_mac_address(sender_mac, arp_header->ar_hln);

    // Printing Sender IP address
    printf("\t|-Sender IP: ");
    print_ip_address(sender_ip, arp_header->ar_pln);

    // Printing Target MAC address
    printf("\t|-Target MAC: ");
    print_mac_address(target_mac, arp_header->ar_hln);

    // Printing Target IP address
    printf("\t|-Target IP: ");
    print_ip_address(target_ip, arp_header->ar_pln);
}
