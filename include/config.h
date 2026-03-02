#ifndef CONFIG_H
#define CONFIG_H

#include "users.h"
#include <map>
#include <string>

static const std::map<std::string, UserRole> ROLE_MAP = {
    {"USER", UserRole::USER},
    {"ADMIN", UserRole::ADMIN},
    {"CLIENT", UserRole::USER}};

class Config {
public:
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

  Config(const std::string &address, int port, UserRole role, int index,
         const std::string &lib);

  Config()
      : _address("127.0.0.1"), _port(5555), _role(UserRole::USER), _index(0),
        _lib("MyLib") {};

private:
  std::string _address;
  int _port;
  UserRole _role;
  int _index;
  std::string _lib;

  static bool _is_valid_address(const std::string &address);
  static bool _is_valid_port(int port);
  static bool _is_valid_index(int index);
  static bool _is_valid_lib(const std::string &lib);
};

Config load_from_params(int argc, char *argv[]);

std::ostream &operator<<(std::ostream &os, const Config &conf);

#endif
