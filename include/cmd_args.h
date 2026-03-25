#pragma once

#include "application_data.h"
#include "config.h"
#include "network_config.h"

UserRole map_role(const std::string &role);
void usage(const char *progname);
Config load_from_params(int argc, char **argv);

std::ostream &operator<<(std::ostream &os, const Config &conf);
std::ostream &operator<<(std::ostream &os, const NetworkConfig &conf);

std::ostream &operator<<(std::ostream &os, const ApplicationData &app_data);
std::ostream &operator<<(std::ostream &os, VectorType type);
VectorType map_type(const std::string &type);

inline const std::unordered_map<std::string, VectorType> TYPE_MAP = {
    {"CHAR", VectorType::CHAR},
    {"INT", VectorType::INT},
    {"FLOAT", VectorType::FLOAT}};
