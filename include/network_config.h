#pragma once

#include "users.h"
#include <string>

class NetworkConfig {
public:
  NetworkConfig() = default;
  NetworkConfig(const std::string &address, int port, UserRole role);

  void set_address(const std::string &address);
  std::string get_address() const;

  void set_port(int port);
  int get_port() const;

  void set_role(UserRole role);
  UserRole get_role() const;

private:
  std::string _address = "127.0.0.1";
  int _port = 5555;
  UserRole _role = UserRole::USER;

  static bool _is_valid_address(const std::string &address);
  static bool _is_valid_port(int port);
};
