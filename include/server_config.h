#pragma once

#include "logger.h"
#include "network_config.h"
#include <string>

class ServerConfig {
public:
  ServerConfig() = default;

  // Делегирование NetworkConfig
  void set_address(const std::string &address);
  std::string get_address() const;

  void set_port(int port);
  int get_port() const;

  void set_role(UserRole role);
  UserRole get_role() const;

  // Параметры сервера
  void set_scalar(float scalar);
  float get_scalar() const;

  void set_log_file(const std::string &log_file);
  std::string get_log_file() const;

  void set_console_level(LogLevel level);
  LogLevel get_console_level() const;

  void set_file_level(LogLevel level);
  LogLevel get_file_level() const;

private:
  NetworkConfig _net_conf; // хранит адрес, порт, роль
  float _scalar = 2.5f;
  std::string _log_file = "server.log";
  LogLevel _console_level = LogLevel::INFO;
  LogLevel _file_level = LogLevel::DEBUG;
};
