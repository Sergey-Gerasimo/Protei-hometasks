#include "enb.h"
#include "logger.h"
#include <algorithm>
#include <cmath>

ENodeB::ENodeB(int id, float x, float power, float radius, int max_conn,
               int buffer_size)
    : id_(id), x_(x), power_(power), radius_(radius),
      max_connections_(max_conn), buffer_size_per_ue_(buffer_size) {
  Logger::debug("ENodeB " + std::to_string(id_) + " created");
}

float ENodeB::calculateSignalStrength(float ue_x) const {
  float dist = std::abs(ue_x - x_);
  if (dist > radius_)
    return 0.0f;
  return power_ / (1.0f + dist);
}

bool ENodeB::canAcceptConnection() const {
  std::lock_guard<std::mutex> lock(mtx_);
  return connected_ues_.size() < (size_t)max_connections_;
}

bool ENodeB::addUe(int tmsi) {
  Logger::debug("ENodeB " + std::to_string(id_) +
                "::addUe TMSI=" + std::to_string(tmsi));
  std::lock_guard<std::mutex> lock(mtx_);

  if (connected_ues_.size() >= (size_t)max_connections_) {
    Logger::warn("ENodeB " + std::to_string(id_) +
                 ": cannot add UE, max connections reached");
    return false;
  }
  if (std::find(connected_ues_.begin(), connected_ues_.end(), tmsi) !=
      connected_ues_.end()) {
    Logger::warn("ENodeB " + std::to_string(id_) +
                 ": UE TMSI=" + std::to_string(tmsi) + " already connected");
    return false;
  }
  connected_ues_.push_back(tmsi);
  ue_buffers_[tmsi] = {};
  Logger::info("ENodeB " + std::to_string(id_) +
               ": added UE TMSI=" + std::to_string(tmsi) +
               ", total=" + std::to_string(connected_ues_.size()));
  return true;
}
void ENodeB::removeUe(int tmsi) {
  std::lock_guard<std::mutex> lock(mtx_);
  Logger::debug("ENodeB " + std::to_string(id_) +
                "::removeUe TMSI=" + std::to_string(tmsi));
  auto it = std::find(connected_ues_.begin(), connected_ues_.end(), tmsi);
  if (it != connected_ues_.end()) {
    connected_ues_.erase(it);
    ue_buffers_.erase(tmsi);
    Logger::info("ENodeB " + std::to_string(id_) +
                 " removed UE TMSI=" + std::to_string(tmsi));
  }
}

void ENodeB::bufferSms(int tmsi, const std::string &sms_data) {
  std::lock_guard<std::mutex> lock(mtx_);
  auto it = ue_buffers_.find(tmsi);
  if (it != ue_buffers_.end()) {
    if (it->second.size() < (size_t)buffer_size_per_ue_) {
      it->second.push_back(sms_data);
      Logger::debug("ENodeB " + std::to_string(id_) +
                    " buffered SMS for TMSI=" + std::to_string(tmsi));
    } else {
      Logger::warn("ENodeB " + std::to_string(id_) +
                   " buffer full for TMSI=" + std::to_string(tmsi));
    }
  }
}

std::vector<std::string> ENodeB::fetchPendingSms(int tmsi) {
  std::lock_guard<std::mutex> lock(mtx_);
  auto it = ue_buffers_.find(tmsi);
  if (it == ue_buffers_.end())
    return {};
  std::vector<std::string> result = std::move(it->second);
  it->second.clear();
  Logger::debug("ENodeB " + std::to_string(id_) + " fetched " +
                std::to_string(result.size()) +
                " SMS for TMSI=" + std::to_string(tmsi));
  return result;
}
