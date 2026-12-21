#include "ft_ping.h"

uint16_t build_checksum(void* packet, size_t packet_len) {
  uint8_t* buf = packet;
  uint32_t sum = 0;
  uint16_t word;

  for (; packet_len > 1; packet_len -= 2, buf += 2) {
    memcpy(&word, buf, sizeof(word));
    sum += word;
  }
  if (packet_len == 1)
    sum += *buf;

  sum = (sum >> 16) + (sum & 0xffff);
  sum += (sum >> 16);
  return (uint16_t)~sum;
}

long long timeval_to_usec(struct timeval tv) {
  return tv.tv_sec * 1000000L + tv.tv_usec;
}

double timeval_to_ms(struct timeval tv) {
  return (double)tv.tv_sec * 1000.0 + (double)tv.tv_usec / 1000.0;
}

struct timeval usec_to_timeval(long long us) {
  struct timeval tv = {.tv_sec = us / 1000000, .tv_usec = us % 1000000};
  return tv;
}
