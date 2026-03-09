#include "app.h"
#include "application_data.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

static void _scan_floats(float &a, float &b, float &c, float &d,
                         std::istringstream &args) {
  args >> a >> b >> c >> d;
}

static void _scan_ints(int &a, int &b, int &c, int &d,
                       std::istringstream &args) {
  args >> a >> b >> c >> d;
}

static void _scan_chars(char &a, char &b, char &c, char &d,
                        std::istringstream &args) {
  args >> a >> b >> c >> d;
}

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
  float fa, fb, fc, fd;
  char ca, cb, cc, cd;
  int ia, ib, ic, id;

  VectorType current_type = _data.get_type();

  switch (current_type) {
  case VectorType::CHAR:
    _scan_chars(ca, cb, cc, cd, args);
    _data.set_vector(ca, cb, cc, cd);
    break;
  case VectorType::INT:
    _scan_ints(ia, ib, ic, id, args);
    _data.set_vector(ia, ib, ic, id);
    break;
  case VectorType::FLOAT:
    _scan_floats(fa, fb, fc, fd, args);
    _data.set_vector(fa, fb, fc, fd);
    break;
  case VectorType::UNDEFINED:
    throw std::logic_error("Ошибка: Нельзя ввести вектор до указания его типа");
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
  std::cout << _conf;
  main_loop();
  return 0;
}
