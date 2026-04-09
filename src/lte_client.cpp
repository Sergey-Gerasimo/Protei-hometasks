#include "lte_client.h"
#include "logger.h"
#include <arpa/inet.h>
#include <cstring>
#include <stdexcept>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

LteClient::LteClient(const std::string &address, int port)
    : address_(address), port_(port), sock_(-1) {
  Logger::debug("LteClient created for " + address_ + ":" +
                std::to_string(port_));
}

LteClient::~LteClient() {
  Logger::debug("LteClient destructor");
  disconnect();
}

void LteClient::connect() {
  Logger::info("LteClient::connect() called");
  std::lock_guard<std::mutex> lock(mtx_);
  if (sock_ != -1) {
    Logger::warn("Already connected");
    return;
  }
  sock_ = socket(AF_INET, SOCK_STREAM, 0);
  if (sock_ < 0) {
    Logger::error("socket creation failed: " + std::string(strerror(errno)));
    throw std::runtime_error("socket failed");
  }
  Logger::debug("Socket created, fd=" + std::to_string(sock_));
  struct sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port_);
  if (inet_pton(AF_INET, address_.c_str(), &addr.sin_addr) <= 0) {
    Logger::error("Invalid address: " + address_);
    close(sock_);
    sock_ = -1;
    throw std::runtime_error("invalid address");
  }
  if (::connect(sock_, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    Logger::error("connect failed: " + std::string(strerror(errno)));
    close(sock_);
    sock_ = -1;
    throw std::runtime_error("connect failed");
  }
  Logger::info("Connected successfully to " + address_ + ":" +
               std::to_string(port_));
}

void LteClient::disconnect() {
  Logger::info("LteClient::disconnect() called");
  std::lock_guard<std::mutex> lock(mtx_);
  if (sock_ != -1) {
    close(sock_);
    sock_ = -1;
    recv_buffer_.clear();
    Logger::debug("Socket closed");
  }
}

bool LteClient::isConnected() const {
  std::lock_guard<std::mutex> lock(mtx_);
  return sock_ != -1;
}

void LteClient::sendLine(const std::string &line) {
  Logger::debug("sendLine: '" + line + "'");
  std::lock_guard<std::mutex> lock(mtx_);
  if (sock_ == -1) {
    Logger::error("sendLine: not connected");
    throw std::runtime_error("not connected");
  }
  std::string data = line + "\n";
  ssize_t sent = send(sock_, data.c_str(), data.size(), 0);
  if (sent != (ssize_t)data.size()) {
    Logger::error("send failed, sent=" + std::to_string(sent) +
                  " expected=" + std::to_string(data.size()));
    throw std::runtime_error("send failed");
  }
  Logger::debug("sendLine: sent " + std::to_string(sent) + " bytes");
}

std::string LteClient::receiveLine() {
  Logger::debug("receiveLine: start");
  std::lock_guard<std::mutex> lock(mtx_);
  if (sock_ == -1) {
    Logger::error("receiveLine: not connected");
    throw std::runtime_error("not connected");
  }

  size_t pos = recv_buffer_.find('\n');
  if (pos != std::string::npos) {
    std::string line = recv_buffer_.substr(0, pos);
    recv_buffer_.erase(0, pos + 1);
    Logger::debug("receiveLine: from buffer: '" + line + "'");
    return line;
  }

  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(sock_, &fds);
  struct timeval tv = {2, 0}; // 2 sec timeout
  Logger::debug("receiveLine: calling select with timeout 2s");
  int ret = select(sock_ + 1, &fds, nullptr, nullptr, &tv);
  if (ret <= 0) {
    if (ret == 0)
      Logger::debug("receiveLine: select timeout");
    else
      Logger::error("receiveLine: select error: " +
                    std::string(strerror(errno)));
    return "";
  }

  char buf[4096];
  ssize_t n = recv(sock_, buf, sizeof(buf), 0);
  if (n <= 0) {
    if (n == 0)
      Logger::debug("receiveLine: connection closed by peer");
    else
      Logger::error("receiveLine: recv error: " + std::string(strerror(errno)));
    return "";
  }
  Logger::debug("receiveLine: received " + std::to_string(n) + " bytes");
  recv_buffer_.append(buf, n);
  pos = recv_buffer_.find('\n');
  if (pos == std::string::npos) {
    Logger::warn("receiveLine: no newline in received data");
    return "";
  }
  std::string line = recv_buffer_.substr(0, pos);
  recv_buffer_.erase(0, pos + 1);
  Logger::debug("receiveLine: extracted line: '" + line + "'");
  return line;
}

std::vector<std::string> LteClient::receiveUntilEmpty() {
  Logger::debug("receiveUntilEmpty: start");
  std::vector<std::string> lines;
  while (true) {
    std::string line = receiveLine();
    if (line.empty()) {
      Logger::debug("receiveUntilEmpty: got empty line, breaking");
      break;
    }
    lines.push_back(line);
    Logger::debug("receiveUntilEmpty: got line: '" + line + "'");
  }
  Logger::debug("receiveUntilEmpty: total " + std::to_string(lines.size()) +
                " lines");
  return lines;
}

std::string LteClient::tryReceiveLine() {
  std::lock_guard<std::mutex> lock(mtx_);
  if (sock_ == -1)
    return "";
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(sock_, &fds);
  struct timeval tv = {0, 0};
  if (select(sock_ + 1, &fds, nullptr, nullptr, &tv) <= 0)
    return "";
  char buf[4096];
  ssize_t n = recv(sock_, buf, sizeof(buf), MSG_DONTWAIT);
  if (n <= 0)
    return "";
  recv_buffer_.append(buf, n);
  size_t pos = recv_buffer_.find('\n');
  if (pos == std::string::npos)
    return "";
  std::string line = recv_buffer_.substr(0, pos);
  recv_buffer_.erase(0, pos + 1);
  return line;
}
