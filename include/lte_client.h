#pragma once

#include <mutex>
#include <string>
#include <vector>

class LteClient {
public:
  LteClient(const std::string &address, int port);
  ~LteClient();

  void connect();
  void disconnect();
  bool isConnected() const;

  void sendLine(const std::string &line);
  std::string receiveLine();                    // blocking
  std::vector<std::string> receiveUntilEmpty(); // read until empty line
  std::string tryReceiveLine();                 // non-blocking

private:
  std::string address_;
  int port_;
  int sock_;
  mutable std::mutex mtx_;
  std::string recv_buffer_;
};
