#include "cmd_args.h"
#include "server.h"
#include "server_config.h"
#include <array>

int main(int argc, char *argv[]) {
  ServerConfig cfg = load_server_config(argc, argv);

  auto handler = [scalar =
                      cfg.get_scalar()](const std::array<float, 4> &input) {
    std::array<float, 4> output;
    for (size_t i = 0; i < 4; ++i)
      output[i] = input[i] * scalar;
    return output;
  };

  Server server(cfg.get_port(), handler, cfg.get_console_level(),
                cfg.get_file_level(), cfg.get_log_file());
  server.run();

  return 0;
}
