#pragma once

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class ENodeB {
public:
  ENodeB(int id, float x, float power, float radius, int max_conn,
         int buffer_size);

  float calculateSignalStrength(float ue_x) const;
  bool canAcceptConnection() const;
  bool addUe(int tmsi);
  void removeUe(int tmsi);
  void bufferSms(int tmsi, const std::string &sms_data);
  std::vector<std::string> fetchPendingSms(int tmsi);

  int getId() const { return id_; }
  float getX() const { return x_; }

private:
  int id_;
  float x_;
  float power_;
  float radius_;
  int max_connections_;
  int buffer_size_per_ue_;
  std::unordered_map<int, std::vector<std::string>> ue_buffers_;
  std::vector<int> connected_ues_;
  mutable std::mutex mtx_;
};
