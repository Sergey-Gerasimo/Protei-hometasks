#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

class LteClient;

class ApplicationData {
public:
  ApplicationData() = default;

  void set_imei(const std::string &imei) { _imei = imei; }
  std::string get_imei() const { return _imei; }

  void set_imsi(const std::string &imsi) { _imsi = imsi; }
  std::string get_imsi() const { return _imsi; }

  void set_msisdn(const std::string &msisdn) { _msisdn = msisdn; }
  std::string get_msisdn() const { return _msisdn; }

  void set_position_x(float x) { _pos_x = x; }
  float get_position_x() const { return _pos_x; }

  void set_active(bool active) { _active = active; }
  bool is_active() const { return _active; }

  void set_tmsi(const std::string &tmsi) { _tmsi = tmsi; }
  std::string get_tmsi() const { return _tmsi; }

  void set_current_enb_id(int id) { _current_enb_id = id; }
  int get_current_enb_id() const { return _current_enb_id; }

  void set_current_signal(float sig) { _current_signal = sig; }
  float get_current_signal() const { return _current_signal; }

  void add_received_sms(const std::string &from, const std::string &text) {
    _received_sms.emplace_back(from, text);
  }
  const auto &get_received_sms() const { return _received_sms; }

  void set_sent_status(int msg_id, const std::string &status) {
    _sent_status[msg_id] = status;
  }
  const auto &get_sent_status() const { return _sent_status; }
  int get_next_msg_id() { return ++_next_msg_id; }

  void set_lte_client(std::shared_ptr<LteClient> client);
  std::shared_ptr<LteClient> get_lte_client() const;

private:
  std::string _imei, _imsi, _msisdn;
  float _pos_x = 0.0f;
  bool _active = false;
  std::string _tmsi;
  int _current_enb_id = -1;
  float _current_signal = 0.0f;

  std::vector<std::pair<std::string, std::string>> _received_sms;
  std::map<int, std::string> _sent_status;
  int _next_msg_id = 0;

  std::shared_ptr<LteClient> _lte_client;
};
