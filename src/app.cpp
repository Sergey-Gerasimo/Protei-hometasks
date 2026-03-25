#include "app.h"
#include "application_data.h"
#include "cmd_args.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

Application::Application(const Config &conf) : _conf(conf) {}

Application::Application() : _conf(Config()) {}

Application::Application(const std::string &address, int port, UserRole role,
                         int index, const std::string &lib)
    : _conf(Config(address, port, role, index, lib)) {}

void Application::add_command(const std::string &name, CommandHandler handler,
                              const std::string &description) {
  _commands[name] = {handler, description};
}

void Application::fill_vector(std::istringstream &args) {
  float a, b, c, d;
  args >> a >> b >> c >> d;
  switch (_data.get_type()) {
  case VectorType::CHAR:
    _data.set_vector(static_cast<char>(a), static_cast<char>(b),
                     static_cast<char>(c), static_cast<char>(d));
    break;
  case VectorType::INT:
    _data.set_vector(static_cast<int>(a), static_cast<int>(b),
                     static_cast<int>(c), static_cast<int>(d));
    break;
  case VectorType::FLOAT:
    _data.set_vector(a, b, c, d);
    break;
  default:
    throw std::logic_error("Тип вектора не задан");
  }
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
      std::cout << "Неизвестная команда. Введите 'help' для списка команд.\n";
    }
  }
}

int Application::run() {
  std::cout << this->_conf;
  main_loop();
  return 0;
}
