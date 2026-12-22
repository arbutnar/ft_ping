#ifndef FT_PING_H
#define FT_PING_H

#include <argp.h>
#include <arpa/inet.h>
#include <errno.h>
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
#define PING_DEFAULT_INTERVAL_SEC 1
#define PING_MIN_INTERVAL_SEC 0.2
#define PING_MAX_INTERVAL_SEC INT_MAX

typedef struct {
  struct icmphdr header;
  char payload[PING_MAX_PAYLOAD_SIZE];
  size_t payload_len;
  size_t packet_len;
  struct timeval send_time;
} t_icmpkt;

typedef struct {
  size_t count;
  size_t payload_size;
  double send_interval;
  bool verbose;
} t_flags;

typedef struct {
  int sockfd;
  int nhosts;
  char** hosts;
  struct sockaddr_in dest_addr;
  char dest_ip[INET_ADDRSTRLEN];
  unsigned long request_count;
  unsigned long reply_count;
  double rtts[5];
  t_flags flags;
} t_ping;

enum Rtt_stats { CURR, MIN, MAX, SUM, SUM_SQ };

// parse.c
void parse_args(int argc, char* argv[], t_ping* ping);

// request.c
void print_ping_header(char* host, t_ping ping);
void send_echo_request(t_ping* ping, t_icmpkt* icmpkt);

// reply.c
int receive_echo_reply(t_ping* ping);

// utils.c
uint16_t build_checksum(void* packet, size_t packet_len);
long long timeval_to_usec(struct timeval tv);
double timeval_to_ms(struct timeval tv);
struct timeval usec_to_timeval(long long us);

#endif /* FT_PING_H */