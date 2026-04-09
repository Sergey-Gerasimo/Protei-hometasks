#include "config.h"
#include "network_config.h"
#include <stdexcept>

Config::Config(const std::string &address, int port, UserRole role, int index,
               const std::string &lib, const std::string &logFile)
    : _net_conf(address, port, role) {
  set_index(index);
  set_lib(lib);
  set_log_file(logFile);
}

void Config::set_address(const std::string &address) {
  _net_conf.set_address(address);
}

std::string Config::get_address() const { return _net_conf.get_address(); }

void Config::set_index(int index) {
  if (index < 0)
    throw std::invalid_argument("Index cannot be negative");
  _index = index;
}

int Config::get_index() const { return _index; }

void Config::set_port(int port) { _net_conf.set_port(port); }

int Config::get_port() const { return _net_conf.get_port(); }

void Config::set_role(UserRole role) { _net_conf.set_role(role); }

UserRole Config::get_role() const { return _net_conf.get_role(); }

void Config::set_lib(const std::string &lib) {
  if (lib.empty())
    throw std::invalid_argument("Library name cannot be empty");
  _lib = lib;
}

std::string Config::get_lib() const { return _lib; }

void Config::set_log_file(const std::string &logFile) { _log_file = logFile; }

std::string Config::get_log_file() const { return _log_file; }

bool Config::_is_valid_index(int index) { return index >= 0; }

bool Config::_is_valid_lib(const std::string &lib) { return !lib.empty(); }

std::ostream &operator<<(std::ostream &os, const Config &conf) {
  os << "Configuration:\n"
     << "\tAddress: " << conf.get_address() << "\n"
     << "\tPort: " << conf.get_port() << "\n"
     << "\tIndex: " << conf.get_index() << "\n"
     << "\tRole: " << conf.get_role() << "\n"
     << "\tLibrary: " << conf.get_lib() << "\n"
     << "\tLog file: " << conf.get_log_file() << "\n"
     << "\tIMEI: " << conf.get_imei() << "\n"
     << "\tIMSI: " << conf.get_imsi() << "\n"
     << "\tMSISDN: " << conf.get_msisdn() << "\n"
     << "\tStart X: " << conf.get_start_x() << "\n";
  return os;
}
