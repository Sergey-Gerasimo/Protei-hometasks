#pragma once

#include "network_config.h"
#include "users.h"
#include <string>

class Config {
public:
  Config() = default;
  Config(const std::string &address, int port, UserRole role, int index,
         const std::string &lib, const std::string &logFile = "app.log");

  void set_address(const std::string &address);
  std::string get_address() const;

  void set_port(int port);
  int get_port() const;

  void set_role(UserRole role);
  UserRole get_role() const;

  void set_index(int index);
  int get_index() const;

  void set_lib(const std::string &lib);
  std::string get_lib() const;

  void set_log_file(const std::string &logFile);
  std::string get_log_file() const;

  // LTE parameters
  void set_imei(const std::string &imei) { _imei = imei; }
  std::string get_imei() const { return _imei; }

  void set_imsi(const std::string &imsi) { _imsi = imsi; }
  std::string get_imsi() const { return _imsi; }

  void set_msisdn(const std::string &msisdn) { _msisdn = msisdn; }
  std::string get_msisdn() const { return _msisdn; }

  void set_start_x(float x) { _start_x = x; }
  float get_start_x() const { return _start_x; }

private:
  NetworkConfig _net_conf;
  int _index = 0;
  std::string _lib = "mylib";
  std::string _log_file = "app.log";

  std::string _imei, _imsi, _msisdn;
  float _start_x = 0.0f;

  static bool _is_valid_index(int index);
  static bool _is_valid_lib(const std::string &lib);
};

std::ostream &operator<<(std::ostream &os, const Config &conf);
