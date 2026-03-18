#ifndef CONNECTION_TEST_H
#define CONNECTION_TEST_H

#include <stdexcept>
#include <string>

class ConnectionError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class ConnectionTest {
public:
  ConnectionTest(const std::string &address, int port);
  void test() const;

private:
  std::string _address;
  int _port;
  bool try_connect() const;
};

#endif
