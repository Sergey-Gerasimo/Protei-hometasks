#pragma once

#include <optional>
#include <string>
#include <unordered_map>

struct SubscriberData {
  std::string imei;
  std::string imsi;
  std::string msisdn;
  int tmsi = -1;
  int current_enb_id = -1;
};

class HLR_VLR {
public:
  int registerUe(const std::string &imsi, const std::string &imei,
                 const std::string &msisdn, int enb_id);
  void updateLocation(const std::string &imsi, int enb_id);
  std::optional<int> getTmsiByMsisdn(const std::string &msisdn) const;
  std::optional<SubscriberData> getByTmsi(int tmsi) const;
  std::optional<SubscriberData> getByImsi(const std::string &imsi) const;

private:
  std::unordered_map<std::string, SubscriberData> by_imsi;
  std::unordered_map<std::string, int> msisdn_to_tmsi;
  std::unordered_map<int, std::string> tmsi_to_imsi;
  int next_tmsi = 1000;
  int allocateTmsi();
};
