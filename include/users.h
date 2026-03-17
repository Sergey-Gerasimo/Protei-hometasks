#ifndef USRERS_H
#define USRERS_H

#include <iostream>

enum class UserRole { USER = 0, ADMIN = 1 };

inline const std::unordered_map<std::string, UserRole> ROLE_MAP = {
    {"USER", UserRole::USER}, {"ADMIN", UserRole::ADMIN}};

inline std::ostream &operator<<(std::ostream &os, UserRole role) {
  switch (role) {
  case UserRole::USER:
    os << "USER";
    break;
  case UserRole::ADMIN:
    os << "ADMIN";
    break;
  default:
    os << "UNKNOWN";
  }
  return os;
}

#endif
