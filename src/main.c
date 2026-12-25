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

static int create_icmp_socket(t_ping* ping) {
  int sockfd;

  sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
  if (sockfd == -1) {
    if (errno == EPERM || errno == EACCES)
      fprintf(stderr, "ft_ping: Lacking privilege for icmp socket.\n");
    else
      perror("ft_ping: socket");
    exit(EXIT_FAILURE);
  }
  if (ping->flags.ttl > 0) {
    int ttl = (int)ping->flags.ttl;
    if (setsockopt(sockfd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0) {
      perror("ping: setsockopt");
      exit(1);
    }
  }
  return sockfd;
}

long long calc_send_interval(t_ping* ping, t_icmpkt* icmpkt) {
  struct timeval now;
  long long send_interval_usec, interval;

  send_interval_usec = (long long)(ping->flags.send_interval * 1000000);
  if (ping->request_count_reached)
    send_interval_usec += (long long)(ping->flags.linger * 1000000);
  gettimeofday(&now, NULL);
  interval = send_interval_usec -
             (timeval_to_usec(now) - timeval_to_usec(icmpkt->send_time));
  if (interval < 0)
    interval = 0;

  return interval;
}

int run_select(int sockfd, t_ping* ping, t_icmpkt* icmpkt) {
  fd_set readfds;
  long long send_interval_usec;
  struct timeval send_timeout;
  int readyfds;

  FD_ZERO(&readfds);
  FD_SET(sockfd, &readfds);
  send_interval_usec = calc_send_interval(ping, icmpkt);
  if (send_interval_usec == 0 && ping->request_count_reached)
    return -1;
  send_timeout = usec_to_timeval(send_interval_usec);
  readyfds = select(sockfd + 1, &readfds, NULL, NULL, &send_timeout);
  if (readyfds == -1) {
    if (errno == EINTR)
      return -1;
    perror("ft_ping: select");
    exit(EXIT_FAILURE);
  }
  return readyfds;
}

int main(int argc, char** argv) {
  t_flags flags = {.linger = PING_DEFAULT_LINGER_SEC,
                   .payload_size = PING_DEFAULT_PAYLOAD_SIZE,
                   .send_interval = PING_DEFAULT_INTERVAL_SEC};
  t_ping ping = {.flags = flags};
  t_icmpkt icmpkt = {0};
  int readyfds;

  set_siganction();
  parse_args(argc, argv, &ping);
  ping.sockfd = create_icmp_socket(&ping);

  for (int i = 0; i < ping.nhosts; i++) {
    char* target = ping.hosts[i];
    reset_ping_stats(&ping);
    resolve_ping_target(target, &ping);
    print_ping_header(target, ping);
    send_icmp_echo_request(&ping, &icmpkt);
    while (!g_sigint &&
           (ping.flags.count == 0 || ping.reply_count < ping.flags.count)) {
      readyfds = run_select(ping.sockfd, &ping, &icmpkt);
      if (readyfds == -1)
        break;
      else if (readyfds == 0)
        send_icmp_echo_request(&ping, &icmpkt);
      else
        receive_icmp_packet(&ping);
    }
    print_ping_stats(target, &ping);
  }
  return ping.exit_status;
}
