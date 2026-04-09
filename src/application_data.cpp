#include "application_data.h"
#include "lte_client.h"

void ApplicationData::set_lte_client(std::shared_ptr<LteClient> client) {
  _lte_client = client;
}

std::shared_ptr<LteClient> ApplicationData::get_lte_client() const {
  return _lte_client;
}
