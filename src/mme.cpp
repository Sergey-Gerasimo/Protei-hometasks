#include "mme.h"
#include "logger.h"
#include <algorithm>
#include <sstream>

MME::MME(std::vector<std::shared_ptr<ENodeB>> &enbs, HLR_VLR &hlr)
    : enbs_(enbs), hlr_(hlr), running_(false) {
  Logger::debug("MME created with " + std::to_string(enbs_.size()) + " eNBs");
}

MME::~MME() { stop(); }

void MME::start() {
  Logger::info("MME starting");
  running_ = true;
  timer_thread_ = std::thread(&MME::timerLoop, this);
}

void MME::stop() {
  Logger::info("MME stopping");
  running_ = false;
  if (timer_thread_.joinable())
    timer_thread_.join();
}

void MME::timerLoop() {
  Logger::debug("MME timer loop started");
  while (running_) {
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    checkUeTimeouts();
    retrySmsDelivery();
  }
  Logger::debug("MME timer loop ended");
}

void MME::checkUeTimeouts() {
  std::lock_guard<std::mutex> lock(mtx_);
  auto now = std::chrono::steady_clock::now();
  for (auto it = ue_last_activity_.begin(); it != ue_last_activity_.end();) {
    if (now - it->second > std::chrono::seconds(30)) {
      int tmsi = it->first;
      auto sub = hlr_.getByTmsi(tmsi);
      if (sub) {
        for (auto &enb : enbs_)
          enb->removeUe(tmsi);
        Logger::info("MME: UE TMSI=" + std::to_string(tmsi) +
                     " timed out, removed");
      }
      it = ue_last_activity_.erase(it);
    } else {
      ++it;
    }
  }
}

void MME::retrySmsDelivery() {
  std::lock_guard<std::mutex> lock(mtx_);
  auto now = std::chrono::steady_clock::now();
  for (auto &pair : pending_sms_) {
    int dst_tmsi = pair.first;
    auto &sms_list = pair.second;
    for (auto it = sms_list.begin(); it != sms_list.end();) {
      if (it->delivered) {
        it = sms_list.erase(it);
        continue;
      }
      if (now >= it->expiry) {
        Logger::info(
            "MME: SMS msg_id=" + std::to_string(it->msg_id) +
            " expired, notifying src TMSI=" + std::to_string(it->src_tmsi));
        sendStatusToUe(it->src_tmsi, it->msg_id, false);
        it = sms_list.erase(it);
      } else {
        auto sub = hlr_.getByTmsi(dst_tmsi);
        if (sub && sub->current_enb_id != -1) {
          Logger::info(
              "MME: delivering SMS msg_id=" + std::to_string(it->msg_id) +
              " to TMSI=" + std::to_string(dst_tmsi));
          sendSmsToUe(dst_tmsi, *it);
          it->delivered = true;
        }
        ++it;
      }
    }
  }
}

void MME::sendSmsToUe(int dst_tmsi, const SmsEntry &sms) {
  auto sub = hlr_.getByTmsi(dst_tmsi);
  if (!sub || sub->current_enb_id == -1)
    return;
  for (auto &enb : enbs_) {
    if (enb->getId() == sub->current_enb_id) {
      std::string src_msisdn = "unknown";
      auto src_sub = hlr_.getByTmsi(sms.src_tmsi);
      if (src_sub)
        src_msisdn = src_sub->msisdn;
      std::string sms_line = "M " + std::to_string(dst_tmsi) + " " +
                             src_msisdn + " " + std::to_string(sms.msg_id) +
                             " " + sms.text;
      enb->bufferSms(dst_tmsi, sms_line);
      Logger::debug("MME: buffered SMS for TMSI=" + std::to_string(dst_tmsi) +
                    " at eNB " + std::to_string(enb->getId()));
      break;
    }
  }
}

void MME::sendStatusToUe(int src_tmsi, int msg_id, bool delivered) {
  auto sub = hlr_.getByTmsi(src_tmsi);
  if (!sub || sub->current_enb_id == -1)
    return;
  for (auto &enb : enbs_) {
    if (enb->getId() == sub->current_enb_id) {
      std::string status_line = "m " + std::to_string(src_tmsi) + " " +
                                std::to_string(msg_id) + " " +
                                (delivered ? "1" : "0");
      enb->bufferSms(src_tmsi, status_line);
      Logger::debug(
          "MME: buffered status for TMSI=" + std::to_string(src_tmsi) +
          " at eNB " + std::to_string(enb->getId()));
      break;
    }
  }
}

std::string MME::processCommand(int client_fd, const std::string &cmd) {
  Logger::info("MME::processCommand fd=" + std::to_string(client_fd) +
               " cmd='" + cmd + "'");
  std::istringstream iss(cmd);
  std::string type;
  iss >> type;

  try {
    if (type == "R") {
      std::string imsi;
      float x;
      iss >> imsi >> x;
      Logger::debug("MME: R command, IMSI=" + imsi + " X=" + std::to_string(x));
      std::ostringstream resp;
      for (auto &enb : enbs_) {
        float sig = enb->calculateSignalStrength(x);
        if (sig > 0) {
          resp << "ENB_LIST " << enb->getId() << ":" << sig << "\n";
          Logger::debug("MME: eNB " + std::to_string(enb->getId()) +
                        " signal=" + std::to_string(sig));
        }
      }
      resp << "\n";
      Logger::debug("MME: R response:\n" + resp.str());
      return resp.str();
    } else if (type == "A") {
      std::string imsi, imei, msisdn;
      int enb_id;
      iss >> imsi >> imei >> msisdn >> enb_id;
      Logger::info("MME: A command, IMSI=" + imsi + " IMEI=" + imei +
                   " MSISDN=" + msisdn + " eNB=" + std::to_string(enb_id));

      auto enb_it = std::find_if(enbs_.begin(), enbs_.end(), [enb_id](auto &e) {
        return e->getId() == enb_id;
      });
      if (enb_it == enbs_.end()) {
        Logger::warn("MME: eNB " + std::to_string(enb_id) + " not found");
        return "REG_FAIL no such eNB\n";
      }
      Logger::debug("MME: found eNB " + std::to_string(enb_id));

      if (!(*enb_it)->canAcceptConnection()) {
        Logger::warn("MME: eNB " + std::to_string(enb_id) + " is full");
        return "REG_FAIL eNB full\n";
      }
      Logger::debug("MME: eNB can accept connection");

      int tmsi = hlr_.registerUe(imsi, imei, msisdn, enb_id);
      Logger::info("MME: HLR returned TMSI=" + std::to_string(tmsi));

      Logger::debug("MME: calling addUe for eNB " + std::to_string(enb_id) +
                    " with TMSI=" + std::to_string(tmsi));
      bool added = (*enb_it)->addUe(tmsi);
      Logger::debug("MME: addUe returned " +
                    std::string(added ? "true" : "false"));
      if (!added) {
        Logger::error("MME: failed to add UE to eNB " + std::to_string(enb_id));
        return "REG_FAIL cannot add UE\n";
      }
      Logger::debug("MME: UE added to eNB");

      {
        Logger::debug("MME: locking mutex to update ue_last_activity_");
        std::lock_guard<std::mutex> lock(mtx_);
        ue_last_activity_[tmsi] = std::chrono::steady_clock::now();
      }
      Logger::debug("MME: updated last activity for TMSI=" +
                    std::to_string(tmsi));

      std::string result = "REG_OK " + std::to_string(tmsi) + "\n";
      Logger::info("MME: registration success, returning: '" + result + "'");
      return result;
    } else if (type == "MEASURE") {
      std::string tmsi_str;
      float x;
      iss >> tmsi_str >> x;
      int tmsi = std::stoi(tmsi_str);
      Logger::debug("MME: MEASURE TMSI=" + std::to_string(tmsi) +
                    " X=" + std::to_string(x));
      {
        std::lock_guard<std::mutex> lock(mtx_);
        ue_last_activity_[tmsi] = std::chrono::steady_clock::now();
      }
      std::ostringstream resp;
      for (auto &enb : enbs_) {
        float sig = enb->calculateSignalStrength(x);
        if (sig > 0) {
          resp << "ENB_LIST " << enb->getId() << ":" << sig << "\n";
        }
      }
      // Добавляем ожидающие SMS для данного TMSI
      auto sub = hlr_.getByTmsi(tmsi);
      if (sub && sub->current_enb_id != -1) {
        for (auto &enb : enbs_) {
          if (enb->getId() == sub->current_enb_id) {
            auto pending = enb->fetchPendingSms(tmsi);
            Logger::info("MME: fetched " + std::to_string(pending.size()) +
                         " pending SMS for TMSI=" + std::to_string(tmsi));
            for (const auto &sms_line : pending) {
              resp << sms_line << "\n";
              Logger::info("MME: adding SMS to response: '" + sms_line + "'");
            }
            break;
          }
        }
      } else {
        Logger::debug("MME: no subscriber found or eNB invalid for TMSI=" +
                      std::to_string(tmsi));
      }
      resp << "\n";
      return resp.str();
    } else if (type == "HO") {
      std::string tmsi_str;
      int old_id, new_id;
      iss >> tmsi_str >> old_id >> new_id;
      int tmsi = std::stoi(tmsi_str);
      Logger::info("MME: HO TMSI=" + std::to_string(tmsi) + " from eNB " +
                   std::to_string(old_id) + " to " + std::to_string(new_id));
      auto sub = hlr_.getByTmsi(tmsi);
      if (!sub) {
        Logger::warn("MME: HO failed, TMSI not found");
        return "HO_FAIL\n";
      }
      auto old_enb =
          std::find_if(enbs_.begin(), enbs_.end(),
                       [old_id](auto &e) { return e->getId() == old_id; });
      auto new_enb =
          std::find_if(enbs_.begin(), enbs_.end(),
                       [new_id](auto &e) { return e->getId() == new_id; });
      if (old_enb == enbs_.end() || new_enb == enbs_.end()) {
        Logger::warn("MME: HO failed, eNB not found");
        return "HO_FAIL\n";
      }
      (*old_enb)->removeUe(tmsi);
      if (!(*new_enb)->addUe(tmsi)) {
        Logger::warn("MME: HO failed, cannot add to new eNB");
        return "HO_FAIL\n";
      }
      hlr_.updateLocation(sub->imsi, new_id);
      Logger::info("MME: HO successful");
      return "HO_OK\n";
    } else if (type == "M") {
      std::string tmsi_src_str, dst_msisdn, msg_id_str, text;
      iss >> tmsi_src_str >> dst_msisdn >> msg_id_str;
      std::getline(iss, text);
      if (!text.empty() && text.front() == ' ')
        text.erase(0, 1);
      int src_tmsi = std::stoi(tmsi_src_str);
      int msg_id = std::stoi(msg_id_str);
      Logger::info("MME: SMS from TMSI=" + std::to_string(src_tmsi) + " to " +
                   dst_msisdn + " msg_id=" + std::to_string(msg_id));
      auto dst_tmsi_opt = hlr_.getTmsiByMsisdn(dst_msisdn);
      if (!dst_tmsi_opt) {
        Logger::warn("MME: destination MSISDN not registered");
        sendStatusToUe(src_tmsi, msg_id, false);
        return "SMS_ACCEPTED\n";
      }
      int dst_tmsi = *dst_tmsi_opt;
      SmsEntry sms;
      sms.msg_id = msg_id;
      sms.src_tmsi = src_tmsi;
      sms.dst_msisdn = dst_msisdn;
      sms.text = text;
      sms.expiry = std::chrono::steady_clock::now() + std::chrono::seconds(15);
      {
        std::lock_guard<std::mutex> lock(mtx_);
        pending_sms_[dst_tmsi].push_back(sms);
      }
      Logger::info("MME: SMS accepted, pending for TMSI=" +
                   std::to_string(dst_tmsi));
      return "SMS_ACCEPTED\n";
    } else if (type == "m") {
      std::string tmsi_dst_str, msg_id_str, status_str;
      iss >> tmsi_dst_str >> msg_id_str >> status_str;
      int dst_tmsi = std::stoi(tmsi_dst_str);
      int msg_id = std::stoi(msg_id_str);
      bool delivered = (status_str == "1");
      Logger::info(
          "MME: SMS delivery confirmation TMSI=" + std::to_string(dst_tmsi) +
          " msg_id=" + std::to_string(msg_id) +
          " delivered=" + std::to_string(delivered));
      if (delivered) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto &vec = pending_sms_[dst_tmsi];
        auto it =
            std::find_if(vec.begin(), vec.end(), [msg_id](const SmsEntry &s) {
              return s.msg_id == msg_id;
            });
        if (it != vec.end()) {
          sendStatusToUe(it->src_tmsi, it->msg_id, true);
          vec.erase(it);
          Logger::info("MME: SMS delivery confirmed, notified source");
        }
      }
      return "ACK\n";
    }
    Logger::warn("MME: unknown command type: " + type);
    return "UNKNOWN\n";
  } catch (const std::exception &e) {
    Logger::error("MME::processCommand exception: " + std::string(e.what()));
    return "ERROR\n";
  }
}
