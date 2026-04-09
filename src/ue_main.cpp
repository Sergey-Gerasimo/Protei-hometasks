#include "app.h"
#include "cmd_args.h"
#include "logger.h"
#include "lte_client.h"
#include "ue_commands.h"
#include <iostream>

int main(int argc, char *argv[]) {
  Config conf;
  try {
    conf = load_from_params(argc, argv);
  } catch (const std::exception &e) {
    std::cerr << "Configuration error: " << e.what() << "\n";
    return 1;
  }

  std::string log_file = conf.get_log_file();
  if (log_file.empty()) {
    log_file = "ue.log";
  }
  Logger::init(LogLevel::NONE, LogLevel::DEBUG, log_file);
  Logger::info("UE starting");

  Application app(conf);
  auto &data = app.data();
  data.set_imei(conf.get_imei());
  data.set_imsi(conf.get_imsi());
  data.set_msisdn(conf.get_msisdn());
  data.set_position_x(conf.get_start_x());

  auto client =
      std::make_shared<LteClient>(conf.get_address(), conf.get_port());
  data.set_lte_client(client);

  register_ue_commands(app);
  app.add_command("help", [&](Application &a, std::istringstream &) {
    std::cout << "Available commands:\n";
    for (auto &[name, pair] : a.get_commands())
      std::cout << "  " << name << " - " << pair.second << "\n";
  });
  app.add_command("exit",
                  [&](Application &a, std::istringstream &) { a.stop(); });
  app.add_command("quit",
                  [&](Application &a, std::istringstream &) { a.stop(); });

  int res = app.run();

  stop_ue_threads();
  client->disconnect();
  Logger::shutdown();
  return res;
}
