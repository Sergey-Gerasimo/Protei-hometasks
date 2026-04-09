#include "mme.h"
#include "logger.h"
#include <algorithm>
#include <sstream>
#include <thread>

MME::MME(std::vector<std::shared_ptr<ENodeB>> &enbs, HLR_VLR &hlr)
    : enbs_(enbs), hlr_(hlr), running_(false) {}

MME::~MME() { stop(); }

void MME::start() {
  running_ = true;
  timer_thread_ = std::thread(&MME::timerLoop, this);
}

void MME::stop() {
  running_ = false;
  if (timer_thread_.joinable())
    timer_thread_.join();
}

void MME::timerLoop() {
  while (running_) {
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    checkUeTimeouts();
    retrySmsDelivery();
  }
}

void MME::checkUeTimeouts() {
  std::lock_guard<std::mutex> lock(mtx_);
  auto now = std::chrono::steady_clock::now();
  for (auto it = ue_last_activity_.begin(); it != ue_last_activity_.end();) {
    if (now - it->second > std::chrono::seconds(30)) {
      int tmsi = it->first;
      auto sub = hlr_.getByTmsi(tmsi);

      if (sub) {
        sub->current_enb_id = -1;
        for (auto &enb : enbs_)
          enb->removeUe(tmsi);
        Logger::info("MME: UE TMSI=" + std::to_string(tmsi) +
                     " timed out, marked offline");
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

      // Проверка срока жизни
      if (now >= it->expiry) {
        Logger::info(
            "MME: SMS msg_id=" + std::to_string(it->msg_id) +
            " expired, notifying src TMSI=" + std::to_string(it->src_tmsi));
        sendStatusToUe(it->src_tmsi, it->msg_id, false);
        it = sms_list.erase(it);
        continue;
      }

      // Если получатель был офлайн (dst_tmsi == -1), проверяем, не появился ли
      // он
      int current_dst = dst_tmsi;
      if (current_dst == -1) {
        auto tmsi_opt = hlr_.getTmsiByMsisdn(it->dst_msisdn);
        if (tmsi_opt) {
          current_dst = *tmsi_opt;
          // Переносим SMS в очередь активного TMSI
          pending_sms_[current_dst].push_back(*it);
          Logger::info(
              "MME: offline SMS for " + it->dst_msisdn +
              " now active, moved to TMSI=" + std::to_string(current_dst));
          it = sms_list.erase(it);
          continue;
        }
      }

      // Пытаемся доставить, если абонент в сети
      if (current_dst != -1) {
        auto sub = hlr_.getByTmsi(current_dst);
        if (sub && sub->current_enb_id != -1) {
          sendSmsToUe(current_dst, *it);
          it->delivered = true;
          Logger::info(
              "MME: delivered SMS msg_id=" + std::to_string(it->msg_id) +
              " to TMSI=" + std::to_string(current_dst));
        }
      }
      ++it;
    }
  }

  // Удаляем пустые очереди
  for (auto it = pending_sms_.begin(); it != pending_sms_.end();) {
    if (it->second.empty())
      it = pending_sms_.erase(it);
    else
      ++it;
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
      break;
    }
  }
}

std::string MME::processCommand(int client_fd, const std::string &cmd) {
  std::istringstream iss(cmd);
  std::string type;
  iss >> type;
  Logger::debug("MME received from fd=" + std::to_string(client_fd) + ": " +
                cmd);

  if (type == "R") {
    std::string imsi;
    float x;
    iss >> imsi >> x;
    std::ostringstream resp;
    for (auto &enb : enbs_) {
      float sig = enb->calculateSignalStrength(x);
      if (sig > 0)
        resp << "ENB_LIST " << enb->getId() << ":" << sig << "\n";
    }
    resp << "\n";
    return resp.str();
  } else if (type == "A") {
    std::string imsi, imei, msisdn;
    int enb_id;
    iss >> imsi >> imei >> msisdn >> enb_id;
    auto enb_it = std::find_if(enbs_.begin(), enbs_.end(), [enb_id](auto &e) {
      return e->getId() == enb_id;
    });
    if (enb_it == enbs_.end())
      return "REG_FAIL no such eNB\n";
    if (!(*enb_it)->canAcceptConnection())
      return "REG_FAIL eNB full\n";
    int tmsi = hlr_.registerUe(imsi, imei, msisdn, enb_id);
    if (!(*enb_it)->addUe(tmsi))
      return "REG_FAIL cannot add UE\n";
    {
      std::lock_guard<std::mutex> lock(mtx_);
      ue_last_activity_[tmsi] = std::chrono::steady_clock::now();
    }
    return "REG_OK " + std::to_string(tmsi) + "\n";
  } else if (type == "MEASURE") {
    std::string tmsi_str;
    float x;
    iss >> tmsi_str >> x;
    int tmsi = std::stoi(tmsi_str);
    {
      std::lock_guard<std::mutex> lock(mtx_);
      ue_last_activity_[tmsi] = std::chrono::steady_clock::now();
    }
    std::ostringstream resp;
    for (auto &enb : enbs_) {
      float sig = enb->calculateSignalStrength(x);
      if (sig > 0)
        resp << "ENB_LIST " << enb->getId() << ":" << sig << "\n";
    }
    // Добавляем ожидающие SMS
    auto sub = hlr_.getByTmsi(tmsi);
    if (sub && sub->current_enb_id != -1) {
      for (auto &enb : enbs_) {
        if (enb->getId() == sub->current_enb_id) {
          auto pending = enb->fetchPendingSms(tmsi);
          for (const auto &sms_line : pending)
            resp << sms_line << "\n";
          break;
        }
      }
    }
    resp << "\n";
    return resp.str();
  } else if (type == "HO") {
    std::string tmsi_str;
    int old_id, new_id;
    iss >> tmsi_str >> old_id >> new_id;
    int tmsi = std::stoi(tmsi_str);
    auto sub = hlr_.getByTmsi(tmsi);
    if (!sub)
      return "HO_FAIL\n";
    auto old_enb = std::find_if(enbs_.begin(), enbs_.end(), [old_id](auto &e) {
      return e->getId() == old_id;
    });
    auto new_enb = std::find_if(enbs_.begin(), enbs_.end(), [new_id](auto &e) {
      return e->getId() == new_id;
    });
    if (old_enb == enbs_.end() || new_enb == enbs_.end())
      return "HO_FAIL\n";
    (*old_enb)->removeUe(tmsi);
    if (!(*new_enb)->addUe(tmsi))
      return "HO_FAIL\n";
    hlr_.updateLocation(sub->imsi, new_id);
    return "HO_OK\n";
  } else if (type == "M") {
    std::string tmsi_src_str, dst_msisdn, msg_id_str, text;
    iss >> tmsi_src_str >> dst_msisdn >> msg_id_str;
    std::getline(iss, text);
    if (!text.empty() && text.front() == ' ')
      text.erase(0, 1);
    int src_tmsi = std::stoi(tmsi_src_str);
    int msg_id = std::stoi(msg_id_str);

    auto dst_tmsi_opt = hlr_.getTmsiByMsisdn(dst_msisdn);
    int dst_tmsi = dst_tmsi_opt.value_or(-1); // -1 если абонент офлайн

    SmsEntry sms;
    sms.msg_id = msg_id;
    sms.src_tmsi = src_tmsi;
    sms.dst_msisdn = dst_msisdn;
    sms.text = text;
    sms.expiry = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    sms.delivered = false;

    {
      std::lock_guard<std::mutex> lock(mtx_);
      pending_sms_[dst_tmsi].push_back(sms);
    }

    if (dst_tmsi == -1) {
      Logger::info("MME: SMS accepted for offline user " + dst_msisdn);
    } else {
      Logger::info("MME: SMS accepted, pending for TMSI=" +
                   std::to_string(dst_tmsi));
    }
    return "SMS_ACCEPTED\n";
  } else if (type == "m") {
    std::string tmsi_dst_str, msg_id_str, status_str;
    iss >> tmsi_dst_str >> msg_id_str >> status_str;
    int dst_tmsi = std::stoi(tmsi_dst_str);
    int msg_id = std::stoi(msg_id_str);
    bool delivered = (status_str == "1");
    if (delivered) {
      std::lock_guard<std::mutex> lock(mtx_);
      for (auto &pair : pending_sms_) {
        auto &vec = pair.second;
        auto it =
            std::find_if(vec.begin(), vec.end(), [msg_id](const SmsEntry &s) {
              return s.msg_id == msg_id;
            });
        if (it != vec.end()) {
          sendStatusToUe(it->src_tmsi, it->msg_id, true);
          vec.erase(it);
          break;
        }
      }
    }
    return "ACK\n";
  }
  return "UNKNOWN\n";
}
