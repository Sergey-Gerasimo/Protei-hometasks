#pragma once

#include "enb.h"
#include "hlr_vlr.h"
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

struct SmsEntry {
  int msg_id;
  int src_tmsi;
  std::string dst_msisdn;
  std::string text;
  std::chrono::steady_clock::time_point expiry;
  bool delivered = false;
};

class MME {
public:
  MME(std::vector<std::shared_ptr<ENodeB>> &enbs, HLR_VLR &hlr);
  ~MME();

  std::string processCommand(int client_fd, const std::string &cmd);
  void start();
  void stop();

private:
  std::vector<std::shared_ptr<ENodeB>> &enbs_;
  HLR_VLR &hlr_;
  std::unordered_map<int, std::chrono::steady_clock::time_point>
      ue_last_activity_;
  std::unordered_map<int, std::vector<SmsEntry>>
      pending_sms_; // ключ = dst_tmsi, может быть -1
  std::mutex mtx_;
  std::atomic<bool> running_;
  std::thread timer_thread_;

  void timerLoop();
  void checkUeTimeouts();
  void retrySmsDelivery();
  void sendSmsToUe(int dst_tmsi, const SmsEntry &sms);
  void sendStatusToUe(int src_tmsi, int msg_id, bool delivered);
};
