#include "ft_ping.h"

void reset_ping_stats(t_ping* ping) {
  ping->request_count = 0;
  ping->reply_count = 0;
  ping->request_count_reached = false;
  memset(ping->rtts, 0, sizeof(ping->rtts));
}

static unsigned long calc_ping_packet_loss(t_ping* ping) {
  unsigned long packet_loss;

  packet_loss =
      (ping->request_count - ping->reply_count) * 100 / ping->request_count;
  if (packet_loss == 100)
    ping->exit_status = 1;
  return packet_loss;
}

static void calc_ping_rtt_stats(t_ping* ping, double* avg, double* stddev) {
  if (ping->rtts[SUM] == 0 || ping->reply_count == 0)
    return;

  *avg = ping->rtts[SUM] / (double)ping->reply_count;
  double vari =
      ping->rtts[SUM_SQ] / (double)ping->reply_count - (*avg) * (*avg);
  if (vari < 0)
    vari = 0;
  *stddev = sqrt(vari);
}

void print_ping_stats(char* target, t_ping* ping) {
  double avg, stddev;

  printf("--- %s ping statistics ---\n", target);
  printf("%ld packets transmitted, %ld packets received, %ld%% packet loss\n",
         ping->request_count, ping->reply_count, calc_ping_packet_loss(ping));
  if (ping->rtts[SUM] == 0)
    return;
  calc_ping_rtt_stats(ping, &avg, &stddev);
  printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
         ping->rtts[MIN], avg, ping->rtts[MAX], stddev);
}

void resolve_ping_target(char* host, t_ping* ping) {
  struct addrinfo hints = {0};
  struct addrinfo* res;

  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_RAW;
  hints.ai_protocol = IPPROTO_ICMP;
  hints.ai_flags = 0;
  if (getaddrinfo(host, NULL, &hints, &res) != 0) {
    fprintf(stderr, "ft_ping: unknown host\n");  // gai_strerror(ret) ??
    exit(EXIT_FAILURE);
  }
  // cast the pointer to the IPv4-specific layout
  ping->dest_addr = *(struct sockaddr_in*)res->ai_addr;
  inet_ntop(AF_INET, &ping->dest_addr.sin_addr, ping->dest_ip,
            sizeof(ping->dest_ip));
  freeaddrinfo(res);
}
