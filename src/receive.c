#include "ft_ping.h"

int read_icmp_packet(char* buf,
                     size_t buf_len,
                     struct iphdr* iphdr,
                     t_icmpkt* icmpkt) {
  if (buf_len < sizeof(struct iphdr))
    return -1;

  memcpy(iphdr, buf, sizeof(struct iphdr));
  size_t iphdr_len = iphdr->ihl * 4;
  if (buf_len < iphdr_len + sizeof(struct icmphdr))
    return -1;
  memcpy(&icmpkt->header, buf + iphdr_len, sizeof(icmpkt->header));
  icmpkt->payload_len = buf_len - iphdr_len - sizeof(struct icmphdr);
  if (icmpkt->payload_len > PING_MAX_PAYLOAD_SIZE)
    icmpkt->payload_len = PING_MAX_PAYLOAD_SIZE;
  memcpy(icmpkt->payload, buf + iphdr_len + sizeof(struct icmphdr),
         icmpkt->payload_len);
  icmpkt->packet_len = icmpkt->payload_len + sizeof(struct icmphdr);
  memcpy(&icmpkt->send_time, icmpkt->payload, sizeof(struct timeval));
  return 0;
}

int check_icmp_packet(t_ping* ping, t_icmpkt* icmpkt) {
  if (icmpkt->header.type == ICMP_ECHO)
    return -1;
  if (icmpkt->header.type == ICMP_ECHOREPLY) {
    if (icmpkt->header.un.echo.id != htons((uint16_t)getpid()))
      return -1;
    if (build_checksum(&icmpkt, icmpkt->packet_len) != 0)
      printf("checksum mismatch from %s\n", ping->dest_ip);
    return 0;
  }
  // error packet
  return -1;
}

void update_rtt_stats(t_ping* ping, t_icmpkt* icmpkt) {
  struct timeval now;

  if (icmpkt->payload_len < sizeof(struct timeval))
    return;
  gettimeofday(&now, NULL);
  double rtt = timeval_to_ms(now) - timeval_to_ms(icmpkt->send_time);
  ping->rtts[CURR] = rtt;
  if (rtt > ping->rtts[MAX])
    ping->rtts[MAX] = rtt;
  if (rtt < ping->rtts[MIN] || ping->rtts[MIN] == 0)
    ping->rtts[MIN] = rtt;
  ping->rtts[SUM] += rtt;
  ping->rtts[SUM_SQ] += rtt * rtt;
}

void print_echo_reply(const t_ping* ping,
                      struct iphdr* iphdr,
                      t_icmpkt* icmpkt) {
  char address[INET_ADDRSTRLEN];

  inet_ntop(AF_INET, &iphdr->saddr, address, sizeof(address));
  printf("%lu bytes from %s: icmp_seq=%d ttl=%d", icmpkt->packet_len, address,
         ntohs(icmpkt->header.un.echo.sequence), iphdr->ttl);
  if (ping->rtts[CURR] == 0) {
    printf("\n");
    return;
  }
  printf(" time=%.3f ms\n", ping->rtts[CURR]);
}

int receive_icmp_packet(t_ping* ping) {
  char buf[MAX_IPHDR_SIZE + sizeof(struct icmphdr) + PING_MAX_PAYLOAD_SIZE];
  struct iphdr iphdr = {0};
  t_icmpkt icmpkt = {0};

  ssize_t n_bytes = recv(ping->sockfd, buf, sizeof(buf), 0);
  if (n_bytes == -1)
    return -1;
  if (read_icmp_packet(buf, (size_t)n_bytes, &iphdr, &icmpkt) == -1)
    return -1;
  check_icmp_packet(ping, &icmpkt);
  ping->reply_count++;
  update_rtt_stats(ping, &icmpkt);
  print_echo_reply(ping, &iphdr, &icmpkt);
  return 0;
}