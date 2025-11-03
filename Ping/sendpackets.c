#include "sendpackets.h"

int sockfd;
struct sockaddr_ll socket_address;

// List the first active interface with its MAC and IP address
InterfaceDetails *get_active_interface_details() {
    struct ifconf ifc;
    struct ifreq ifr[50];
    int interfaces;
    int i;

    // Create a socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1) {
        perror("Socket creation failed");
        return NULL;
    }

    // Set up the ifconf structure
    ifc.ifc_len = sizeof(ifr);
    ifc.ifc_ifcu.ifcu_buf = (char *)ifr;

    // Get list of interfaces
    if (ioctl(sockfd, SIOCGIFCONF, &ifc) == -1) {
        perror("ioctl SIOCGIFCONF failed");
        close(sockfd);
        return NULL;
    }

    interfaces = ifc.ifc_len / sizeof(struct ifreq);

    // Iterate through interfaces
    for (i = 0; i < interfaces; i++) {
        char *iface_name = ifr[i].ifr_name;

        // Get interface flags
        if (ioctl(sockfd, SIOCGIFFLAGS, &ifr[i]) == -1) {
            perror("ioctl SIOCGIFFLAGS failed");
            continue;
        }

        // Check if the interface is UP and not loopback
        if ((ifr[i].ifr_flags & IFF_UP) && !(ifr[i].ifr_flags & IFF_LOOPBACK)) {
            InterfaceDetails *details = malloc(sizeof(InterfaceDetails));
            if (!details) {
                perror("Memory allocation failed");
                close(sockfd);
                return NULL;
            }

            // Store the interface name
            strncpy(details->name, iface_name, IFNAMSIZ - 1);
            details->name[IFNAMSIZ - 1] = '\0';

            // Get MAC address
            if (ioctl(sockfd, SIOCGIFHWADDR, &ifr[i]) == -1) {
                perror("ioctl SIOCGIFHWADDR failed");
                free(details);
                close(sockfd);
                return NULL;
            }
            memcpy(details->mac, ifr[i].ifr_hwaddr.sa_data, 6);

            // Get IP address
            if (ioctl(sockfd, SIOCGIFADDR, &ifr[i]) == -1) {
                perror("ioctl SIOCGIFADDR failed");
                free(details);
                close(sockfd);
                return NULL;
            }
            details->ip = ((struct sockaddr_in *)&ifr[i].ifr_addr)->sin_addr.s_addr;

            close(sockfd);
            return details;
        }
    }

    // Clean up and return NULL if no active interface is found
    close(sockfd);
    return NULL;
}

void send_arp_packets(uint32_t target_ip) {
    // get name, mac, ip and store it into a struct
    InterfaceDetails *details = get_active_interface_details();
    if (!details) {
        fprintf(stderr, "No active interface found.\n");
        return;
    }

    int sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sockfd < 0) {
        perror("Socket creation failed");
        return;
    }

    uint8_t dest_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    struct eth_header *eth = malloc(sizeof(struct eth_header));
    create_eth_header(eth, details->mac, dest_mac, ETH_P_ARP);

    struct arp_header *arp = malloc(sizeof(struct arp_header));
    create_arp_header(arp, arp_op_request, details->mac, details->ip, dest_mac, target_ip);

    size_t buffer_size = sizeof(struct eth_header) + sizeof(struct arp_header);
    uint8_t *buffer = malloc(buffer_size);
    memcpy(buffer, eth, sizeof(struct eth_header));
    memcpy(buffer + sizeof(struct eth_header), arp, sizeof(struct arp_header));

    struct sockaddr_ll socket_address;
    memset(&socket_address, 0, sizeof(struct sockaddr_ll));
    socket_address.sll_family = AF_PACKET;
    socket_address.sll_protocol = htons(ETH_P_ARP);
    socket_address.sll_ifindex = if_nametoindex(details->name);
    socket_address.sll_halen = ETH_ALEN;
    memcpy(socket_address.sll_addr, dest_mac, ETH_ALEN);

    ssize_t bytes_sent = sendto(sockfd, buffer, buffer_size, 0,
                                (struct sockaddr *)&socket_address,
                                sizeof(socket_address));
    if (bytes_sent < 0) {
        perror("sendto failed");
    } else {
        printf("ARP packet sent successfully on interface %s\n", details->name);
    }

    free(buffer);
    free(eth);
    free(arp);
    close(sockfd);
}

int send_raw_icmp_packet(uint8_t *buffer, size_t buffer_size) {
    int sockfd;
    struct sockaddr_ll socket_address;
    ssize_t bytes_sent;

    // Create a raw socket
    sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sockfd == -1) {
        perror("Socket creation failed");
        return -1;
    }

    // Retrieve active interface details
    InterfaceDetails *iface_details = get_active_interface_details();
    if (!iface_details) {
        fprintf(stderr, "Failed to find an active network interface.\n");
        free(iface_details);
        return -1;
    }

    socket_address.sll_ifindex = if_nametoindex (iface_details -> name);
    if (socket_address.sll_ifindex == 0) {
        perror ("Interface not found");
        close (sockfd);
        return -1;
    }

    // Fill in the destination MAC and other details for the socket_address
    struct ethhdr *eth = (struct ethhdr *)buffer;
    socket_address.sll_family = AF_PACKET;
    socket_address.sll_protocol = htons (ETH_P_IP);
    socket_address.sll_halen = ETH_ALEN;
    memcpy (socket_address.sll_addr, eth->h_dest, ETH_ALEN);

    // Send the packet
    bytes_sent = sendto (sockfd, buffer, buffer_size, 0, (struct sockaddr *)&socket_address, sizeof (socket_address));
    if (bytes_sent < 0) {
        perror ("Packet send failed");
        close (sockfd);
        return -1;
    }

    // Close the socket
    close (sockfd);
    free(iface_details);
    return 0;
}

uint16_t send_ip_packet (struct arp_header *receive_arp_header, int size) {
  size_t send_buffer_size = sizeof (struct eth_header) + sizeof (struct ip_header) + sizeof (struct icmp_echo) + size * sizeof (uint8_t);
  uint8_t *send_buffer = (uint8_t *)malloc (send_buffer_size);

  struct eth_header *send_eth = calloc (1, sizeof (struct eth_header));
  create_eth_header (send_eth, receive_arp_header->tha,
                     receive_arp_header->sha, ethertype_ip);

  struct ip_header *send_ip = calloc (1, sizeof (struct ip_header));
  create_ip_header (send_ip, receive_arp_header->tip, receive_arp_header->sip,
                    ip_protocol_icmp,
                    sizeof (struct ip_header) + sizeof (struct icmp_echo)
                        + size * sizeof (uint8_t));
  send_ip->checksum = cksum (send_ip, 20 + sizeof (struct icmp_header));

  struct icmp_echo *send_icmp
      = calloc (1, sizeof (struct icmp_echo) + size * sizeof (uint8_t));
  create_icmp_echo_header (send_icmp, size);

  // Copy our raw data to buffer and ready to send
  memcpy (send_buffer, send_eth, sizeof (struct eth_header));
  memcpy (send_buffer + sizeof (struct eth_header), send_ip,
          sizeof (struct ip_header));
  memcpy (send_buffer + sizeof (struct eth_header) + sizeof (struct ip_header),
          send_icmp, sizeof (struct icmp_echo) + size * sizeof (uint8_t));
  uint16_t id = send_icmp->identifier;

  // Send raw socket
  send_raw_icmp_packet (send_buffer, send_buffer_size);

  free (send_eth);
  free (send_ip);
  free (send_icmp);
  free (send_buffer);

  // Return id so we can add to icmp list
  return id;
}
