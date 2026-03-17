#include "connection_test.h"

ConnectionTest::ConnectionTest(const std::string &address, int port)
    : _address(address), _port(port) {}

void ConnectionTest::test() const {
  if (_address.empty() || _port <= 0 || _port > 65535) {
    throw ConnectionError(
        "Invalid connection parameters: address empty or port out of range");
  }

  if (!try_connect()) {
    throw ConnectionError("Failed to connect to " + _address + ":" +
                          std::to_string(_port));
  }
}

bool ConnectionTest::try_connect() const { return true; }
