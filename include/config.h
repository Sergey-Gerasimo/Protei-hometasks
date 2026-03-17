#ifndef CONFIG_H
#define CONFIG_H

#include "users.h"
#include <iostream>
#include <string>

class Config {
public:
  Config() = default;
  Config(const std::string &address, int port, UserRole role, int index,
         const std::string &lib, const std::string &logFile = "app.log");

  void set_address(const std::string &address);
  std::string get_address() const;

  void set_index(int index);
  int get_index() const;

  void set_port(int port);
  int get_port() const;

  void set_role(UserRole role);
  UserRole get_role() const;

  void set_lib(const std::string &lib);
  std::string get_lib() const;

  void set_log_file(const std::string &logFile);
  std::string get_log_file() const;

private:
  std::string _address = "127.0.0.1";
  int _port = 5555;
  UserRole _role = UserRole::USER;
  int _index = 0;
  std::string _lib = "mylib";
  std::string _log_file = "app.log";

  static bool _is_valid_address(const std::string &address);
  static bool _is_valid_port(int port);
  static bool _is_valid_index(int index);
  static bool _is_valid_lib(const std::string &lib);
};

UserRole map_role(const std::string &role);
void usage(const char *progname);
Config load_from_params(int argc, char **argv);
std::ostream &operator<<(std::ostream &os, const Config &conf);

#endif
