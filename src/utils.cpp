#include "utils.h"
#include "logger.h"

std::string to_lower(const std::string &s) {
  std::string result = s;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return result;
}

std::string to_upper(const std::string &str) {
  std::string result = str;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::toupper(c); });
  return result;
}

VectorType map_type(const std::string &type) {
  std::string upperType = to_upper(type);
  auto it = TYPE_MAP.find(upperType);
  if (it == TYPE_MAP.end()) {
    throw std::invalid_argument("Неизвестный тип вектора: " + type);
  }
  return it->second;
}

LogLevel parseLevel(const std::string &s) {
  std::string lower;
  for (char ch : s)
    lower += tolower(ch);
  if (lower == "debug")
    return LogLevel::DEBUG;
  if (lower == "info")
    return LogLevel::INFO;
  if (lower == "warn" || lower == "warning")
    return LogLevel::WARN;
  if (lower == "error")
    return LogLevel::ERROR;
  return LogLevel::INFO;
}

UserRole map_role(const std::string &role) {
  std::string upperRole = to_upper(role);
  auto it = ROLE_MAP.find(upperRole);
  if (it == ROLE_MAP.end()) {
    throw std::invalid_argument("Неизвестная роль: " + role);
  }
  return it->second;
}
