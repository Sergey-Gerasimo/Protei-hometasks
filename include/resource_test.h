#ifndef RESOURCE_TEST_H
#define RESOURCE_TEST_H

#include <stdexcept>
#include <string>

class ResourceError : public std::runtime_error {
public:
  explicit ResourceError(const std::string &message)
      : std::runtime_error(message) {}
};

class ResourceTest {
public:
  explicit ResourceTest(const std::string &resourceId);

  void test() const;

  std::string getResourceId() const { return _resourceId; }

private:
  std::string _resourceId;

  bool checkResource() const;
};

#endif
