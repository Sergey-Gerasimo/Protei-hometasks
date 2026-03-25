#pragma once

#include "application_data.h"
#include "config.h"
#include "server_config.h"

UserRole map_role(const std::string &role);
void usage(const char *progname);
Config load_from_params(int argc, char **argv);

std::ostream &operator<<(std::ostream &os, const Config &conf);
std::ostream &operator<<(std::ostream &os, const NetworkConfig &conf);

std::ostream &operator<<(std::ostream &os, const ApplicationData &app_data);
std::ostream &operator<<(std::ostream &os, VectorType type);

ServerConfig load_server_config(int argc, char **argv);
