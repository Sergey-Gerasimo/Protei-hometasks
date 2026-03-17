#include "config.h"
#include "users.h"
#include "utils.h"
#include <getopt.h>
#include <iostream>
#include <regex>
#include <stdexcept>

Config::Config(const std::string &address, int port, UserRole role, int index,
               const std::string &lib, const std::string &logFile) {
  set_address(address);
  set_index(index);
  set_port(port);
  set_lib(lib);
  set_role(role);
  set_log_file(logFile);
}

void Config::set_address(const std::string &address) {
  _is_valid_address(address);
  this->_address = address;
}

std::string Config::get_address() const { return this->_address; }

void Config::set_index(int index) {
  _is_valid_index(index);
  this->_index = index;
}

int Config::get_index() const { return this->_index; }

void Config::set_port(int port) {
  _is_valid_port(port);
  this->_port = port;
}

int Config::get_port() const { return this->_port; }

void Config::set_role(UserRole role) { this->_role = role; }

UserRole Config::get_role() const { return this->_role; }

void Config::set_lib(const std::string &lib) {
  _is_valid_lib(lib);
  this->_lib = lib;
}

std::string Config::get_lib() const { return this->_lib; }

void Config::set_log_file(const std::string &logFile) {
  // Можно добавить проверку, если нужно
  _log_file = logFile;
}

std::string Config::get_log_file() const { return _log_file; }

bool Config::_is_valid_address(const std::string &address) {
  if (address.empty()) {
    throw std::invalid_argument("Адрес не может быть пустым");
  }
  std::regex ipv4_pattern(
      R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
  if (!std::regex_match(address, ipv4_pattern)) {
    throw std::invalid_argument("Некорректный IP-адрес: " + address);
  }
  return true;
}

bool Config::_is_valid_port(int port) {
  if (port < 1 || port > 65535) {
    throw std::invalid_argument(
        "Порт должен быть в диапазоне 1–65535, получено: " +
        std::to_string(port));
  }
  return true;
}

bool Config::_is_valid_index(int index) {
  if (index < 0) {
    throw std::invalid_argument(
        "Индекс не может быть отрицательным, получено: " +
        std::to_string(index));
  }
  return true;
}

bool Config::_is_valid_lib(const std::string &lib) {
  if (lib.empty()) {
    throw std::invalid_argument("Имя библиотеки не может быть пустым");
  }
  return true;
}

UserRole map_role(const std::string &role) {
  std::string upperRole = to_upper(role);
  auto it = ROLE_MAP.find(upperRole);
  if (it == ROLE_MAP.end()) {
    throw std::invalid_argument("Неизвестная роль: " + role);
  }
  return it->second;
}

void usage(const char *progname) {
  std::cerr << "Использование: " << progname << " [опции]\n"
            << "Опции:\n"
            << "  -a <адрес>     IP-адрес (по умолчанию 127.0.0.1)\n"
            << "  -p <порт>      Порт (по умолчанию 5555)\n"
            << "  -r <роль>      Роль: USER, ADMIN (по умолчанию USER)\n"
            << "  -i <индекс>    Индекс (по умолчанию 0)\n"
            << "  -L <библиотека> Библиотека (по умолчанию mylib)\n"
            << "  -l <лог-файл>  Файл для логирования (необязательно)\n";
}

Config load_from_params(int argc, char **argv) {
  Config conf;
  int opt;
  while ((opt = getopt(argc, argv, "a:p:r:i:L:l:")) != -1) {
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
    default:
      usage(argv[0]);
      std::string unknown = argv[optind - 1];
      throw std::invalid_argument("Неизвестный параметр: " + unknown);
    }
  }
  return conf;
}

std::ostream &operator<<(std::ostream &os, const Config &conf) {
  os << "Конфигурация: \n"
     << "\tАдрес: " << conf.get_address() << "\n"
     << "\tПорт: " << conf.get_port() << "\n"
     << "\tИндекс: " << conf.get_index() << "\n"
     << "\tРоль: " << conf.get_role() << "\n"
     << "\tБиблиотека: " << conf.get_lib() << "\n"
     << "\tФайл лога: "
     << (conf.get_log_file().empty() ? "<не задан>" : conf.get_log_file())
     << "\n";
  return os;
}
