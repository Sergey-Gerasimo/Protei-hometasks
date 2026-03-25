#include "config.h"
#include "network_config.h"
#include "users.h"
#include <getopt.h>
#include <stdexcept>

Config::Config(const std::string &address, int port, UserRole role, int index,
               const std::string &lib, const std::string &logFile)
    : _net_conf(address, port, role) {
  set_index(index);
  set_lib(lib);
  set_log_file(logFile);

  auto conf = NetworkConfig(address, port, role);
}

void Config::set_address(const std::string &address) {
  _net_conf.set_address(address);
}

std::string Config::get_address() const { return _net_conf.get_address(); }

void Config::set_index(int index) {
  _is_valid_index(index);
  this->_index = index;
}

int Config::get_index() const { return this->_index; }

void Config::set_port(int port) { _net_conf.set_port(port); }

int Config::get_port() const { return _net_conf.get_port(); }

void Config::set_role(UserRole role) { _net_conf.set_role(role); }

UserRole Config::get_role() const { return _net_conf.get_role(); }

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
