#ifndef FT_PING_H
#define FT_PING_H

#include <argp.h>
#include <arpa/inet.h>
#include <errno.h>
#include <math.h>
#include <netdb.h>
#include <netinet/ip_icmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sysexits.h>
#include <unistd.h>

#define MAX_IPHDR_SIZE 60
#define PING_DEFAULT_PAYLOAD_SIZE 56
#define PING_MIN_PAYLOAD_SIZE 0
#define PING_MAX_PAYLOAD_SIZE \
  UINT16_MAX - MAX_IPHDR_SIZE - (MAX_IPHDR_SIZE + 8 + 8)  // = 65399
// 65535 - 60 (max IP hdr) - 76 (max ICMP error: 8 + 60 inner IP hdr + 8)

#define PING_MIN_TTL 1
#define PING_MAX_TTL 255

#define PING_DEFAULT_INTERVAL_SEC 1
#define PING_MIN_INTERVAL_SEC 0.2
#define PING_MAX_INTERVAL_SEC INT_MAX

#define PING_DEFAULT_LINGER_SEC 10
#define PING_MIN_LINGER_SEC 1
#define PING_MAX_LINGER_SEC INT_MAX

typedef struct {
  struct icmphdr header;
  char payload[PING_MAX_PAYLOAD_SIZE];
  size_t payload_len;
  size_t packet_len;
  struct timeval send_time;
} t_icmpkt;

typedef struct {
  size_t count;
  double send_interval;
  size_t ttl;
  bool verbose;
  size_t linger;
  size_t payload_size;
} t_flags;

typedef struct {
  int exit_status;
  int sockfd;
  int nhosts;
  char** hosts;
  struct sockaddr_in dest_addr;
  char dest_ip[INET_ADDRSTRLEN];
  bool request_count_reached;
  unsigned long request_count;
  unsigned long reply_count;
  unsigned long packet_loss;
  double rtts[5];
  t_flags flags;
} t_ping;

enum Rtt_stats { CURR, MIN, MAX, SUM, SUM_SQ };

// parse.c
void parse_args(int argc, char* argv[], t_ping* ping);

// ping.c
void reset_ping_stats(t_ping* ping);
void print_ping_stats(char* target, t_ping* ping);
void resolve_ping_target(char* host, t_ping* ping);

// send.c
void print_ping_header(char* host, t_ping ping);
void send_icmp_echo_request(t_ping* ping, t_icmpkt* icmpkt);

// receive.c
int receive_icmp_packet(t_ping* ping);

// utils.c
uint16_t build_checksum(void* packet, size_t packet_len);
long long timeval_to_usec(struct timeval tv);
double timeval_to_ms(struct timeval tv);
struct timeval usec_to_timeval(long long us);

#endif /* FT_PING_H */