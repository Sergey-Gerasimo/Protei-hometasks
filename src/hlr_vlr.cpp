#include "hlr_vlr.h"
#include "logger.h"

int HLR_VLR::allocateTmsi() {
  int tmsi = next_tmsi++;
  Logger::debug("HLR_VLR: allocated TMSI=" + std::to_string(tmsi));
  return tmsi;
}

int HLR_VLR::registerUe(const std::string &imsi, const std::string &imei,
                        const std::string &msisdn, int enb_id) {
  Logger::info("HLR_VLR::registerUe IMSI=" + imsi + " IMEI=" + imei +
               " MSISDN=" + msisdn + " eNB=" + std::to_string(enb_id));
  auto it = by_imsi.find(imsi);
  if (it != by_imsi.end()) {
    it->second.current_enb_id = enb_id;
    Logger::debug("HLR_VLR: existing subscriber, TMSI=" +
                  std::to_string(it->second.tmsi));
    return it->second.tmsi;
  }
  int tmsi = allocateTmsi();
  SubscriberData data{imei, imsi, msisdn, tmsi, enb_id};
  by_imsi[imsi] = data;
  msisdn_to_tmsi[msisdn] = tmsi;
  tmsi_to_imsi[tmsi] = imsi;
  Logger::info("HLR_VLR: registered new subscriber, assigned TMSI=" +
               std::to_string(tmsi));
  return tmsi;
}

void HLR_VLR::updateLocation(const std::string &imsi, int enb_id) {
  Logger::debug("HLR_VLR::updateLocation IMSI=" + imsi +
                " eNB=" + std::to_string(enb_id));
  auto it = by_imsi.find(imsi);
  if (it != by_imsi.end())
    it->second.current_enb_id = enb_id;
  else
    Logger::warn("HLR_VLR::updateLocation: IMSI not found");
}

std::optional<int> HLR_VLR::getTmsiByMsisdn(const std::string &msisdn) const {
  auto it = msisdn_to_tmsi.find(msisdn);
  if (it != msisdn_to_tmsi.end()) {
    Logger::debug("HLR_VLR::getTmsiByMsisdn: " + msisdn +
                  " -> TMSI=" + std::to_string(it->second));
    return it->second;
  }
  Logger::debug("HLR_VLR::getTmsiByMsisdn: " + msisdn + " not found");
  return std::nullopt;
}

std::optional<SubscriberData> HLR_VLR::getByTmsi(int tmsi) const {
  auto it = tmsi_to_imsi.find(tmsi);
  if (it == tmsi_to_imsi.end()) {
    Logger::debug("HLR_VLR::getByTmsi: TMSI=" + std::to_string(tmsi) +
                  " not found");
    return std::nullopt;
  }
  return getByImsi(it->second);
}

std::optional<SubscriberData>
HLR_VLR::getByImsi(const std::string &imsi) const {
  auto it = by_imsi.find(imsi);
  if (it == by_imsi.end()) {
    Logger::debug("HLR_VLR::getByImsi: IMSI=" + imsi + " not found");
    return std::nullopt;
  }
  return it->second;
}
