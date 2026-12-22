#include "ft_ping.h"

static volatile sig_atomic_t g_sigint = 0;

static void handle_sigint(int sig) {
  (void)sig;
  g_sigint = 1;
}

static void set_siganction() {
  struct sigaction sa = {0};
  sa.sa_handler = handle_sigint;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGINT, &sa, NULL);
}

void resolve_target(char* host, t_ping* ping) {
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

struct timeval calculate_send_interval(t_flags* flags, t_icmpkt* icmpkt) {
  struct timeval now;
  long long send_interval_usec, interval;

  send_interval_usec = (long long)(flags->send_interval * 1000000);
  gettimeofday(&now, NULL);
  interval = send_interval_usec -
             (timeval_to_usec(now) - timeval_to_usec(icmpkt->send_time));
  if (interval < 0)
    interval = 0;

  return usec_to_timeval(interval);
}

void print_statistics(char* target, t_ping* ping) {
  unsigned long packet_loss;

  packet_loss =
      (ping->request_count - ping->reply_count) * 100 / ping->request_count;
  printf("--- %s ping statistics ---\n", target);
  printf("%ld packets transmitted, %ld packets received, %ld%% packet loss\n",
         ping->request_count, ping->reply_count, packet_loss);
  if (ping->rtts[CURR] == 0)
    return;
  double avg = ping->rtts[SUM] / (double)ping->reply_count;
  double stddev = ping->rtts[SUM_SQ] / (double)ping->reply_count - avg * avg;
  printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
         ping->rtts[MIN], avg, ping->rtts[MAX], stddev);
}

int main(int argc, char** argv) {
  t_flags flags = {.payload_size = PING_DEFAULT_PAYLOAD_SIZE,
                   .send_interval = PING_DEFAULT_INTERVAL_SEC};
  t_ping ping = {.flags = flags};
  t_icmpkt request_icmpkt = {0};
  struct timeval send_interval;

  set_siganction();
  parse_args(argc, argv, &ping);
  ping.sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
  if (ping.sockfd == -1) {
    if (errno == EPERM || errno == EACCES)
      fprintf(stderr, "ft_ping: Lacking privilege for icmp socket.\n");
    else
      perror("ft_ping: socket");
    exit(EXIT_FAILURE);
  }

  for (int i = 0; i < ping.nhosts; i++) {
    char* target = ping.hosts[i];
    resolve_target(target, &ping);
    print_ping_header(target, ping);
    send_echo_request(&ping, &request_icmpkt);
    while (ping.reply_count != ping.flags.count) {
      int readyfds;
      fd_set readfds;

      FD_ZERO(&readfds);
      FD_SET(ping.sockfd, &readfds);
      send_interval = calculate_send_interval(&ping.flags, &request_icmpkt);
      readyfds = select(ping.sockfd + 1, &readfds, NULL, NULL, &send_interval);
      if (readyfds == -1) {
        perror("ft_ping: select");
        exit(EXIT_FAILURE);
      } else if (readyfds == 0)
        send_echo_request(&ping, &request_icmpkt);
      else
        receive_echo_reply(&ping);
    }
    print_statistics(target, &ping);
  }

  return 0;
}
