#pragma once

#include "users.h"
#include <string>

std::string to_lower(const std::string &s);
std::string to_upper(const std::string &s);
UserRole map_role(const std::string &role);
