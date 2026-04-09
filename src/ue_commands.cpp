#include "ue_commands.h"
#include "application_data.h"
#include "logger.h"
#include "lte_client.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>

static std::atomic<bool> g_measure_stop{false};
static std::thread g_measure_thread;
static std::atomic<bool> g_receive_stop{false};
static std::thread g_receive_thread;
static void process_incoming_line(Application &app, const std::string &line);

static std::vector<std::pair<int, float>>
parse_enb_list(const std::string &line) {
  Logger::debug("parse_enb_list: input='" + line + "'");
  std::vector<std::pair<int, float>> res;
  if (line.rfind("ENB_LIST", 0) != 0) {
    Logger::debug("Not an ENB_LIST line");
    return res;
  }
  std::istringstream iss(line.substr(9));
  int id;
  char colon;
  float sig;
  while (iss >> id >> colon >> sig) {
    if (colon == ':') {
      res.emplace_back(id, sig);
      Logger::debug("parse_enb_list: found eNB id=" + std::to_string(id) +
                    " signal=" + std::to_string(sig));
    }
  }
  return res;
}

void ue_receive_loop(Application &app);

static bool do_registration(Application &app) {
  Logger::info("do_registration: starting");
  auto &data = app.data();
  auto client = data.get_lte_client();
  if (!client) {
    Logger::error("do_registration: no LteClient");
    return false;
  }
  std::string cmd =
      "R " + data.get_imsi() + " " + std::to_string(data.get_position_x());
  Logger::info("do_registration: sending '" + cmd + "'");
  client->sendLine(cmd);
  auto responses = client->receiveUntilEmpty();
  Logger::debug("do_registration: received " +
                std::to_string(responses.size()) + " responses");
  for (size_t i = 0; i < responses.size(); ++i)
    Logger::debug("do_registration: response[" + std::to_string(i) + "] = '" +
                  responses[i] + "'");
  std::vector<std::pair<int, float>> all;
  for (auto &r : responses) {
    auto s = parse_enb_list(r);
    all.insert(all.end(), s.begin(), s.end());
  }
  if (all.empty()) {
    Logger::warn("do_registration: no eNB available");
    std::cout << "No eNB available\n";
    return false;
  }
  int best_id = -1;
  float best_sig = -1e9;
  for (auto [id, sig] : all) {
    if (sig > best_sig) {
      best_sig = sig;
      best_id = id;
    }
  }
  Logger::info("do_registration: selected eNB id=" + std::to_string(best_id) +
               " signal=" + std::to_string(best_sig));
  std::string reg_cmd = "A " + data.get_imsi() + " " + data.get_imei() + " " +
                        data.get_msisdn() + " " + std::to_string(best_id);
  Logger::info("do_registration: sending '" + reg_cmd + "'");
  client->sendLine(reg_cmd);
  std::string reply = client->receiveLine();
  Logger::info("do_registration: received reply: '" + reply + "'");
  if (reply.rfind("REG_OK", 0) == 0) {
    std::string tmsi = reply.substr(7);
    data.set_tmsi(tmsi);
    data.set_current_enb_id(best_id);
    data.set_current_signal(best_sig);
    data.set_active(true);
    std::cout << "Registered. TMSI=" << tmsi << ", eNB=" << best_id << "\n";
    Logger::info("do_registration: success, TMSI=" + tmsi);
    return true;
  } else {
    std::cout << "Registration failed: " << reply << "\n";
    Logger::warn("do_registration: failed, reply='" + reply + "'");
    return false;
  }
}

static void do_measurement(Application &app) {
  Logger::debug("do_measurement: start");
  auto &data = app.data();
  if (!data.is_active() || data.get_tmsi().empty()) {
    Logger::debug("do_measurement: not active or no TMSI");
    return;
  }
  auto client = data.get_lte_client();
  if (!client || !client->isConnected()) {
    Logger::debug("do_measurement: client not connected");
    return;
  }
  std::string cmd = "MEASURE " + data.get_tmsi() + " " +
                    std::to_string(data.get_position_x());
  Logger::info("do_measurement: sending '" + cmd + "'");
  client->sendLine(cmd);
  auto responses = client->receiveUntilEmpty();
  Logger::debug("do_measurement: received " + std::to_string(responses.size()) +
                " responses");
  std::vector<std::pair<int, float>> signals;
  for (auto &line : responses) {
    if (line.rfind("ENB_LIST", 0) == 0) {
      auto s = parse_enb_list(line);
      signals.insert(signals.end(), s.begin(), s.end());
    } else {
      process_incoming_line(app, line);
    }
  }
  if (signals.empty()) {
    Logger::debug("do_measurement: no signals");
    return;
  }
  int best_id = -1;
  float best_sig = -1e9;
  for (auto [id, sig] : signals) {
    if (sig > best_sig) {
      best_sig = sig;
      best_id = id;
    }
  }
  Logger::debug("do_measurement: best eNB id=" + std::to_string(best_id) +
                " signal=" + std::to_string(best_sig));
  if (best_id != -1 && best_id != data.get_current_enb_id()) {
    std::string ho_cmd = "HO " + data.get_tmsi() + " " +
                         std::to_string(data.get_current_enb_id()) + " " +
                         std::to_string(best_id);
    Logger::info("do_measurement: sending HO command: '" + ho_cmd + "'");
    client->sendLine(ho_cmd);
    std::string ack = client->receiveLine();
    Logger::info("do_measurement: HO reply: '" + ack + "'");
    if (ack == "HO_OK") {
      data.set_current_enb_id(best_id);
      data.set_current_signal(best_sig);
      std::cout << "Handover to eNB " << best_id << "\n";
      Logger::info("Handover successful to eNB " + std::to_string(best_id));
    } else {
      std::cout << "Handover failed: " << ack << "\n";
      Logger::warn("Handover failed: " + ack);
    }
  } else if (best_id != -1) {
    data.set_current_signal(best_sig);
    Logger::debug("do_measurement: updated signal strength to " +
                  std::to_string(best_sig));
  }
}

void ue_receive_loop(Application &app) {
  Logger::info("ue_receive_loop: started");
  auto &data = app.data();
  auto client = data.get_lte_client();
  while (!g_receive_stop) {
    if (client && client->isConnected()) {
      std::string line = client->tryReceiveLine();
      if (!line.empty()) {
        Logger::debug("ue_receive_loop: received line: '" + line + "'");
        if (line.rfind("M ", 0) == 0) {
          std::istringstream iss(line);
          std::string cmd, tmsi_dst, src_msisdn, msg_id_str, text;
          iss >> cmd >> tmsi_dst >> src_msisdn >> msg_id_str;
          std::getline(iss, text);
          if (!text.empty() && text.front() == ' ')
            text.erase(0, 1);
          Logger::info("ue_receive_loop: incoming SMS for TMSI " + tmsi_dst +
                       " from " + src_msisdn + " msg_id=" + msg_id_str);
          if (tmsi_dst == data.get_tmsi()) {
            data.add_received_sms(src_msisdn, text);
            std::cout << "\n[SMS from " << src_msisdn << "] " << text << "\n> "
                      << std::flush;
            std::string ack = "m " + tmsi_dst + " " + msg_id_str + " 1";
            client->sendLine(ack);
            Logger::info("Sent SMS delivery confirmation: " + ack);
          } else {
            Logger::warn("Received SMS for unknown TMSI " + tmsi_dst);
          }
        } else if (line.rfind("m ", 0) == 0) {
          std::istringstream iss(line);
          std::string cmd, tmsi_src, msg_id_str, status_str;
          iss >> cmd >> tmsi_src >> msg_id_str >> status_str;
          Logger::info("ue_receive_loop: delivery status for TMSI " + tmsi_src +
                       " msg_id=" + msg_id_str + " status=" + status_str);
          if (tmsi_src == data.get_tmsi()) {
            int msg_id = std::stoi(msg_id_str);
            std::string status = (status_str == "1") ? "delivered" : "failed";
            data.set_sent_status(msg_id, status);
            std::cout << "\n[SMS status] ID " << msg_id << ": " << status
                      << "\n> " << std::flush;
          } else {
            Logger::warn("Received status for unknown TMSI " + tmsi_src);
          }
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    } else {
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
  }
  Logger::info("ue_receive_loop: stopped");
}

static void cmd_activate(Application &app, std::istringstream &args) {
  std::string val;
  args >> val;
  bool act = (val == "true" || val == "1" || val == "on");
  Logger::info("cmd_activate: " + std::string(act ? "activate" : "deactivate"));
  auto &data = app.data();
  if (act && !data.is_active()) {
    auto client = data.get_lte_client();
    if (!client) {
      std::cout << "LTE client not initialized\n";
      Logger::error("cmd_activate: LteClient is null");
      return;
    }
    if (!client->isConnected()) {
      try {
        client->connect();
      } catch (const std::exception &e) {
        std::cout << "Connect failed: " << e.what() << "\n";
        Logger::error("cmd_activate: connect failed: " + std::string(e.what()));
        return;
      }
    }
    if (do_registration(app)) {
      if (!g_receive_thread.joinable()) {
        g_receive_stop = false;
        g_receive_thread = std::thread(ue_receive_loop, std::ref(app));
        Logger::info("cmd_activate: started receive thread");
      }
      if (!g_measure_thread.joinable()) {
        g_measure_stop = false;
        g_measure_thread = std::thread([&app]() {
          Logger::info("measurement thread started");
          while (!g_measure_stop && app.data().is_active()) {
            std::this_thread::sleep_for(std::chrono::seconds(5));
            if (app.data().is_active()) {
              Logger::debug("measurement thread: performing measurement");
              do_measurement(app);
            }
          }
          Logger::info("measurement thread stopped");
        });
        Logger::info("cmd_activate: started measurement thread");
      }
    }
  } else if (!act && data.is_active()) {
    g_receive_stop = true;
    if (g_receive_thread.joinable()) {
      g_receive_thread.join();
      Logger::info("cmd_activate: receive thread joined");
    }
    g_measure_stop = true;
    if (g_measure_thread.joinable()) {
      g_measure_thread.join();
      Logger::info("cmd_activate: measurement thread joined");
    }
    data.set_active(false);
    std::cout << "Deactivated\n";
    Logger::info("cmd_activate: deactivated");
  } else {
    std::cout << "Already " << (data.is_active() ? "active" : "inactive")
              << "\n";
  }
}

static void cmd_move(Application &app, std::istringstream &args) {
  float x;
  args >> x;
  Logger::info("cmd_move: new position X=" + std::to_string(x));
  app.data().set_position_x(x);
  std::cout << "Position X = " << x << "\n";
  if (app.data().is_active()) {
    Logger::debug("cmd_move: active, triggering measurement");
    do_measurement(app);
  }
}

static void cmd_sms(Application &app, std::istringstream &args) {
  std::string dst, text;
  args >> dst;
  std::getline(args, text);
  if (!text.empty() && text.front() == ' ')
    text.erase(0, 1);
  if (text.size() >= 2 && text.front() == '"' && text.back() == '"')
    text = text.substr(1, text.size() - 2);
  Logger::info("cmd_sms: to " + dst + " text='" + text + "'");
  if (dst.empty() || text.empty()) {
    std::cout << "Usage: sms <MSISDN> <text>\n";
    Logger::warn("cmd_sms: missing arguments");
    return;
  }
  auto &data = app.data();
  if (!data.is_active()) {
    std::cout << "Not registered\n";
    Logger::warn("cmd_sms: UE not active");
    return;
  }
  int msg_id = data.get_next_msg_id();
  data.set_sent_status(msg_id, "pending");
  auto client = data.get_lte_client();
  std::string sms_cmd = "M " + data.get_tmsi() + " " + dst + " " +
                        std::to_string(msg_id) + " " + text;
  Logger::info("cmd_sms: sending '" + sms_cmd + "'");
  client->sendLine(sms_cmd);
  std::string reply = client->receiveLine();
  Logger::info("cmd_sms: reply: '" + reply + "'");
  if (reply == "SMS_ACCEPTED")
    std::cout << "SMS accepted, ID=" << msg_id << "\n";
  else {
    data.set_sent_status(msg_id, "failed");
    std::cout << "SMS failed: " << reply << "\n";
    Logger::warn("cmd_sms: SMS rejected: " + reply);
  }
}

static void cmd_status(Application &app, std::istringstream &) {
  auto &d = app.data();
  std::cout << "=== UE Status ===\n";
  std::cout << "Active: " << (d.is_active() ? "yes" : "no") << "\n";
  std::cout << "Position X: " << d.get_position_x() << "\n";
  std::cout << "Current eNB: " << d.get_current_enb_id()
            << ", signal: " << d.get_current_signal() << "\n";
  std::cout << "TMSI: " << (d.get_tmsi().empty() ? "none" : d.get_tmsi())
            << "\n";
  std::cout << "IMSI: " << d.get_imsi() << ", MSISDN: " << d.get_msisdn()
            << "\n";
  std::cout << "Sent SMS:\n";
  for (auto &[id, st] : d.get_sent_status())
    std::cout << "  ID " << id << ": " << st << "\n";
  std::cout << "Received SMS:\n";
  for (auto &[from, txt] : d.get_received_sms())
    std::cout << "  From " << from << ": " << txt << "\n";
  Logger::debug("cmd_status: displayed status");
}

void stop_ue_threads() {
  Logger::info("stop_ue_threads: stopping threads");
  g_receive_stop = true;
  if (g_receive_thread.joinable())
    g_receive_thread.join();
  g_measure_stop = true;
  if (g_measure_thread.joinable())
    g_measure_thread.join();
  Logger::info("stop_ue_threads: threads stopped");
}

void register_ue_commands(Application &app) {
  app.add_command("activate", cmd_activate,
                  "ACTIVATE true/false - connect/disconnect");
  app.add_command("move", cmd_move, "MOVE X - change position");
  app.add_command("sms", cmd_sms, "SMS <MSISDN> <text> - send SMS");
  app.add_command("status", cmd_status, "STATUS - show UE status");
  Logger::debug("register_ue_commands: commands registered");
}

static void process_incoming_line(Application &app, const std::string &line) {
  auto &data = app.data();
  auto client = data.get_lte_client();

  if (line.rfind("M ", 0) == 0) {
    std::istringstream iss(line);
    std::string cmd, tmsi_dst, src_msisdn, msg_id_str, text;
    iss >> cmd >> tmsi_dst >> src_msisdn >> msg_id_str;
    std::getline(iss, text);
    if (!text.empty() && text.front() == ' ') {
      text.erase(0, 1);
    }

    Logger::info("Incoming SMS for TMSI " + tmsi_dst + " from " + src_msisdn +
                 " msg_id=" + msg_id_str);

    if (tmsi_dst == data.get_tmsi()) {
      data.add_received_sms(src_msisdn, text);
      std::cout << "\n[SMS from " << src_msisdn << "] " << text << "\n> "
                << std::flush;

      std::string ack = "m " + tmsi_dst + " " + msg_id_str + " 1";
      client->sendLine(ack);
      Logger::info("Sent SMS delivery confirmation: " + ack);
    } else {
      Logger::warn("Received SMS for unknown TMSI " + tmsi_dst);
    }
  } else if (line.rfind("m ", 0) == 0) {
    std::istringstream iss(line);
    std::string cmd, tmsi_src, msg_id_str, status_str;
    iss >> cmd >> tmsi_src >> msg_id_str >> status_str;

    Logger::info("Delivery status for TMSI " + tmsi_src +
                 " msg_id=" + msg_id_str + " status=" + status_str);

    if (tmsi_src == data.get_tmsi()) {
      int msg_id = std::stoi(msg_id_str);
      std::string status = (status_str == "1") ? "delivered" : "failed";
      data.set_sent_status(msg_id, status);
      std::cout << "\n[SMS status] ID " << msg_id << ": " << status << "\n> "
                << std::flush;
    } else {
      Logger::warn("Received status for unknown TMSI " + tmsi_src);
    }
  } else {
    Logger::warn("process_incoming_line: unknown line format: '" + line + "'");
  }
}
