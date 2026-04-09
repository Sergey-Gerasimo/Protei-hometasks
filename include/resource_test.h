#pragma once

#include <stdexcept>
#include <string>

class ResourceError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class ResourceTest {
public:
  explicit ResourceTest(const std::string &resourceId);
  void test() const;

private:
  std::string _resourceId;
  bool checkResource() const;
};
