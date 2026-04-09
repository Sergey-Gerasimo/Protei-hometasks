#include "cmd_args.h"
#include "utils.h"
#include <getopt.h>
#include <iostream>
#include <stdexcept>

void usage(const char *progname) {
  std::cout << "Usage: " << progname << " [options]\n"
            << "Options:\n"
            << "  -a <address>       Server IP (default 127.0.0.1)\n"
            << "  -p <port>          Server port (default 5555)\n"
            << "  -r <role>          USER or ADMIN (default USER)\n"
            << "  -i <index>         Index (default 0)\n"
            << "  -L <lib>           Library name (default mylib)\n"
            << "  -l <logfile>       Log file (optional)\n"
            << "  --imei <IMEI>      IMEI (required for LTE)\n"
            << "  --imsi <IMSI>      IMSI (required for LTE)\n"
            << "  --msisdn <MSISDN>  MSISDN (required for LTE)\n"
            << "  --x <X>            Initial X coordinate (required for LTE)\n";
}

Config load_from_params(int argc, char **argv) {
  Config conf;
  static struct option long_options[] = {{"imei", required_argument, 0, 1000},
                                         {"imsi", required_argument, 0, 1001},
                                         {"msisdn", required_argument, 0, 1002},
                                         {"x", required_argument, 0, 1003},
                                         {0, 0, 0, 0}};
  int opt;
  while ((opt = getopt_long(argc, argv, "a:p:r:i:L:l:", long_options,
                            nullptr)) != -1) {
    switch (opt) {
    case 'a':
      conf.set_address(optarg);
      break;
    case 'p':
      conf.set_port(std::stoi(optarg));
      break;
    case 'r':
      conf.set_role(map_role(optarg));
      break;
    case 'i':
      conf.set_index(std::stoi(optarg));
      break;
    case 'L':
      conf.set_lib(optarg);
      break;
    case 'l':
      conf.set_log_file(optarg);
      break;
    case 1000:
      conf.set_imei(optarg);
      break;
    case 1001:
      conf.set_imsi(optarg);
      break;
    case 1002:
      conf.set_msisdn(optarg);
      break;
    case 1003:
      conf.set_start_x(std::stof(optarg));
      break;
    default:
      usage(argv[0]);
      throw std::invalid_argument("Unknown option");
    }
  }
  return conf;
}
