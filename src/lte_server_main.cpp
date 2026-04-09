#include "logger.h"
#include "lte_server.h"
#include <getopt.h>
#include <iostream>

void usage(const char *prog) {
  std::cerr << "Usage: " << prog << " -p <port> -c <enb_config.json>\n";
}

int main(int argc, char *argv[]) {
  int port = 5555;
  std::string config_file = "bases.json";
  int opt;
  while ((opt = getopt(argc, argv, "p:c:")) != -1) {
    switch (opt) {
    case 'p':
      port = std::stoi(optarg);
      break;
    case 'c':
      config_file = optarg;
      break;
    default:
      usage(argv[0]);
      return 1;
    }
  }
  Logger::init(LogLevel::DEBUG, LogLevel::DEBUG, "server.log");
  Logger::info("LTE Server starting on port " + std::to_string(port) +
               ", config: " + config_file);
  try {
    LteServer server(port, config_file);
    server.run();
  } catch (const std::exception &e) {
    Logger::error(std::string("Fatal error: ") + e.what());
    return 1;
  }
  Logger::shutdown();
  return 0;
}
