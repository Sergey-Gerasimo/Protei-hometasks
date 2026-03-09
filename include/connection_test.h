#ifndef CONNECTION_TEST_H
#define CONNECTION_TEST_H

#include <stdexcept>
#include <string>

class ConnectionError : public std::runtime_error {
public:
  explicit ConnectionError(const std::string &message)
      : std::runtime_error(message) {}
};

class ConnectionTest {
public:
  ConnectionTest(const std::string &address = "127.0.0.1", int port = 8080);
  void test() const;

  std::string getAddress() const { return _address; }
  int getPort() const { return _port; }

private:
  std::string _address;
  int _port;

  bool try_connect() const;
};

#endif
