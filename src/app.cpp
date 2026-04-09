#include "app.h"
#include "utils.h"
#include <iostream>
#include <sstream>

Application::Application(const Config &conf) : _conf(conf) {}

Application::Application() : _conf(Config()) {}

Application::Application(const std::string &address, int port, UserRole role,
                         int index, const std::string &lib)
    : _conf(Config(address, port, role, index, lib)) {}

void Application::add_command(const std::string &name, CommandHandler handler,
                              const std::string &description) {
  _commands[name] = {handler, description};
}

void Application::main_loop() {
  std::string line;
  _is_run = true;

  while (_is_run) {
    std::cout << "> ";
    std::getline(std::cin, line);
    if (line.empty())
      continue;

    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;
    cmd = to_lower(cmd);

    auto it = _commands.find(cmd);
    if (it != _commands.end()) {
      it->second.first(*this, iss);
    } else {
      std::cout << "Unknown command. Type 'help' for list.\n";
    }
  }
}

int Application::run() {
  std::cout << _conf;
  main_loop();
  return 0;
}
