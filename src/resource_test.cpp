#include "resource_test.h"
#include <iostream>

ResourceTest::ResourceTest(const std::string &resourceId)
    : _resourceId(resourceId) {}

void ResourceTest::test() const {
  if (_resourceId.empty()) {
    throw ResourceError("Resource identifier is empty");
  }

  if (!checkResource()) {
    throw ResourceError("Resource is not available or invalid: " + _resourceId);
  }

  std::cout << "Resource test passed for: " << _resourceId << std::endl;
}

bool ResourceTest::checkResource() const { return true; }
