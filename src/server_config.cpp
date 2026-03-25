#include "server_config.h"

void ServerConfig::set_address(const std::string &address) {
  _net_conf.set_address(address);
}

std::string ServerConfig::get_address() const {
  return _net_conf.get_address();
}

void ServerConfig::set_port(int port) { _net_conf.set_port(port); }

int ServerConfig::get_port() const { return _net_conf.get_port(); }

void ServerConfig::set_role(UserRole role) { _net_conf.set_role(role); }

UserRole ServerConfig::get_role() const { return _net_conf.get_role(); }

void ServerConfig::set_scalar(float scalar) { _scalar = scalar; }

float ServerConfig::get_scalar() const { return _scalar; }

void ServerConfig::set_log_file(const std::string &log_file) {
  _log_file = log_file;
}

std::string ServerConfig::get_log_file() const { return _log_file; }

void ServerConfig::set_console_level(LogLevel level) { _console_level = level; }

LogLevel ServerConfig::get_console_level() const { return _console_level; }

void ServerConfig::set_file_level(LogLevel level) { _file_level = level; }

LogLevel ServerConfig::get_file_level() const { return _file_level; }
