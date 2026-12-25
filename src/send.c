#include "ft_ping.h"

void print_ping_header(char* host, t_ping ping) {
  printf("PING %s (%s): %ld data bytes\n", host, ping.dest_ip,
         ping.flags.payload_size);
}

void build_icmp_echo_request(t_ping* ping, t_icmpkt* icmpkt) {
  icmpkt->header.code = 0;  // boh perchè?
  icmpkt->header.type = ICMP_ECHO;
  icmpkt->header.un.echo.id = htons((uint16_t)getpid());
  icmpkt->header.un.echo.sequence = htons((uint16_t)ping->request_count);

  size_t i = 0;
  gettimeofday(&icmpkt->send_time, NULL);
  if (ping->flags.payload_size >= sizeof(struct timeval)) {
    i = sizeof(struct timeval);
    memcpy(icmpkt->payload, &icmpkt->send_time, sizeof(struct timeval));
  }
  for (; i < ping->flags.payload_size; i++)
    icmpkt->payload[i] = (char)i;

  icmpkt->packet_len = sizeof(icmpkt->header) + ping->flags.payload_size;
  icmpkt->header.checksum = 0;
  icmpkt->header.checksum = build_checksum(icmpkt, icmpkt->packet_len);
}

void send_icmp_echo_request(t_ping* ping, t_icmpkt* icmpkt) {
  if (ping->request_count_reached)
    return;
  build_icmp_echo_request(ping, icmpkt);

  if (sendto(ping->sockfd, icmpkt, icmpkt->packet_len, 0,
             (struct sockaddr*)&ping->dest_addr, sizeof(ping->dest_addr)) < 0) {
    perror("ping: sending packet");
    exit(EXIT_FAILURE);
  }
  ping->request_count++;
  if (ping->request_count == ping->flags.count)
    ping->request_count_reached = true;
}