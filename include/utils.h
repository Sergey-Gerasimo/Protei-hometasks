#ifndef UTILS_H
#define UTILS_H

#include <string>

std::string to_lower(const std::string &s);
std::string to_upper(const std::string &str);

constexpr uint32_t hash_djb2(const char *str) {
  uint32_t hash = 5381;
  while (*str) {
    hash = ((hash << 5) + hash) +
           static_cast<unsigned char>(*str++); // hash * 33 + c
  }
  return hash;
}

#endif
