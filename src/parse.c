#include "ft_ping.h"

static struct argp_option options[] = {
    // name, key, arg, flags, doc, group
    {NULL, 0, NULL, 0, "Options valid for all request types:\n", 1},
    {"count", 'c', "NUMBER", 0, "stop after sending NUMBER packets", 0},
    {"interval", 'i', "NUMBER", 0,
     "wait NUMBER seconds between sending each packet", 0},
    {"verbose", 'v', NULL, 0, "verbose output", 0},
    {NULL, 0, NULL, 0, "Options valid for --echo requests:\n", 2},
    {"size", 's', "NUMBER", 0, "send NUMBER data octets", 0},
    {0}};

size_t parse_ul_opt(char* arg, struct argp_state* state) {
  char* endptr;
  size_t num = strtoul(arg, &endptr, 0);
  if (*endptr != '\0')
    argp_error(state, "invalid value (`%s' near `%s')", arg, endptr);

  return num;
}

size_t parse_ul_w_limits(char* arg,
                         size_t min,
                         size_t max,
                         struct argp_state* state) {
  size_t num = parse_ul_opt(arg, state);

  if (num > max)
    argp_error(state, "option value too big: %s\n", arg);
  if (num < min)
    argp_error(state, "option value too small: %s\n", arg);
  return num;
}

double parse_double_opt(char* arg, struct argp_state* state) {
  char* endptr;
  double num = strtod(arg, &endptr);
  if (*endptr != '\0')
    argp_error(state, "invalid value (`%s' near `%s')", arg, endptr);

  return num;
}

double parse_double_w_limits(char* arg,
                             double min,
                             double max,
                             struct argp_state* state) {
  double num = parse_double_opt(arg, state);

  if (num > max)
    argp_error(state, "option value too big: %s\n", arg);
  if (num < min)
    argp_error(state, "option value too small: %s\n", arg);
  return num;
}

static error_t parse_opt(int key, char* arg, struct argp_state* state) {
  t_ping* ping = state->input;

  switch (key) {
    case 'i':
      ping->flags.send_interval = parse_double_w_limits(
          arg, PING_MIN_INTERVAL_SEC, PING_MAX_INTERVAL_SEC, state);
      break;
    case 'c':
      ping->flags.count = parse_ul_opt(arg, state);
      break;
    case 'v':
      ping->flags.verbose = true;
      break;
    case 's':
      ping->flags.payload_size = parse_ul_w_limits(
          arg, PING_MIN_PAYLOAD_SIZE, PING_MAX_PAYLOAD_SIZE, state);
      break;
    case ARGP_KEY_ARGS:  // all remaining non-option arguments
      ping->hosts = state->argv + state->next;
      ping->nhosts = state->argc - state->next;
      break;
    case ARGP_KEY_NO_ARGS:                        // no host given
      argp_error(state, "missing host operand");  // prints hint, exits 64
      break;
    default:
      return ARGP_ERR_UNKNOWN;
  }
  return 0;
}

struct argp argp = {
    .options = options,
    .parser = parse_opt,
    .args_doc = "HOST ...",
    .doc = "Send ICMP ECHO_REQUEST packets to network hosts.",
};

void parse_args(int argc, char* argv[], t_ping* ping) {
  argp_parse(&argp, argc, argv, 0, NULL, ping);
}
