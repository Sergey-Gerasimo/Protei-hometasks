#include "utils.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>

std::string to_lower(const std::string &s) {
  std::string result = s;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return result;
}

std::string to_upper(const std::string &s) {
  std::string result = s;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::toupper(c); });
  return result;
}

UserRole map_role(const std::string &role) {
  std::string upper = to_upper(role);
  auto it = ROLE_MAP.find(upper);
  if (it == ROLE_MAP.end())
    throw std::invalid_argument("Unknown role: " + role);
  return it->second;
}
