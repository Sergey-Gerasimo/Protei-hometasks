#include "network_config.h"
#include <regex>

NetworkConfig::NetworkConfig(const std::string &address, int port,
                             UserRole role) {
  set_address(address);
  set_port(port);
  set_role(role);
}

void NetworkConfig::set_address(const std::string &address) {
  _is_valid_address(address);
  this->_address = address;
}

std::string NetworkConfig::get_address() const { return this->_address; }

void NetworkConfig::set_port(int port) {
  _is_valid_port(port);
  this->_port = port;
}

int NetworkConfig::get_port() const { return this->_port; }

void NetworkConfig::set_role(UserRole role) { this->_role = role; }
UserRole NetworkConfig::get_role() const { return this->_role; }

bool NetworkConfig::_is_valid_port(int port) {
  if (port < 1 || port > 65535) {
    throw std::invalid_argument(
        "Порт должен быть в диапазоне 1–65535, получено: " +
        std::to_string(port));
  }
  return true;
}

bool NetworkConfig::_is_valid_address(const std::string &address) {
  if (address.empty()) {
    throw std::invalid_argument("Адрес не может быть пустым");
  }
  std::regex ipv4_pattern(
      R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
  if (!std::regex_match(address, ipv4_pattern)) {
    throw std::invalid_argument("Некорректный IP-адрес: " + address);
  }
  return true;
}
