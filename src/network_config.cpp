#include "network_config.h"
#include <regex>
#include <stdexcept>

NetworkConfig::NetworkConfig(const std::string &address, int port,
                             UserRole role) {
  set_address(address);
  set_port(port);
  set_role(role);
}

void NetworkConfig::set_address(const std::string &address) {
  if (address.empty())
    throw std::invalid_argument("Address cannot be empty");
  std::regex ipv4_pattern(
      R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
  if (!std::regex_match(address, ipv4_pattern))
    throw std::invalid_argument("Invalid IPv4 address: " + address);
  _address = address;
}

std::string NetworkConfig::get_address() const { return _address; }

void NetworkConfig::set_port(int port) {
  if (port < 1 || port > 65535)
    throw std::invalid_argument("Port must be in range 1-65535");
  _port = port;
}

int NetworkConfig::get_port() const { return _port; }

void NetworkConfig::set_role(UserRole role) { _role = role; }

UserRole NetworkConfig::get_role() const { return _role; }

bool NetworkConfig::_is_valid_address(const std::string &address) {
  try {
    NetworkConfig tmp;
    tmp.set_address(address);
    return true;
  } catch (...) {
    return false;
  }
}

bool NetworkConfig::_is_valid_port(int port) {
  return port >= 1 && port <= 65535;
}
