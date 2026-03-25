#pragma once

#include "application_data.h"
#include "logger.h"
#include "users.h"
#include <cctype>
#include <string>

std::string to_lower(const std::string &s);
std::string to_upper(const std::string &str);
UserRole map_role(const std::string &role);

VectorType map_type(const std::string &type);
LogLevel parseLevel(const std::string &s);
inline const std::unordered_map<std::string, VectorType> TYPE_MAP = {
    {"CHAR", VectorType::CHAR},
    {"INT", VectorType::INT},
    {"FLOAT", VectorType::FLOAT}};
