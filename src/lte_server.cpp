#include "lte_server.h"
#include "logger.h"
#include <arpa/inet.h>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

using json = nlohmann::json;

LteServer *LteServer::instance_ = nullptr;

LteServer::LteServer(int port, const std::string &enb_config_file)
    : port_(port), pool_(std::make_unique<ThreadPool>(4)), listen_sock_(-1),
      running_(false) {
  Logger::info("LteServer constructor: port=" + std::to_string(port) +
               ", config=" + enb_config_file);
  loadEnbConfig(enb_config_file);
  mme_ = std::make_unique<MME>(enbs_, hlr_);
  instance_ = this;
}

LteServer::~LteServer() {
  Logger::info("LteServer destructor");
  shutdown();
  if (listen_sock_ != -1)
    close(listen_sock_);
}

void LteServer::loadEnbConfig(const std::string &filename) {
  Logger::debug("Loading eNB config from " + filename);
  std::ifstream f(filename);
  if (!f.is_open()) {
    Logger::error("Cannot open " + filename);
    throw std::runtime_error("Cannot open " + filename);
  }
  json data = json::parse(f);
  for (auto &item : data) {
    int id = item["id"];
    float x = item["x"];
    float power = item["power"];
    float radius = item["radius"];
    int max_conn = item["max_connections"];
    int buf_size = item["buffer_size"];
    enbs_.push_back(
        std::make_shared<ENodeB>(id, x, power, radius, max_conn, buf_size));
    Logger::info("Added eNB " + std::to_string(id) +
                 " at x=" + std::to_string(x));
  }
  Logger::info("Loaded " + std::to_string(enbs_.size()) + " eNodeBs");
}

void LteServer::signalHandler(int sig) {
  Logger::info("Received signal " + std::to_string(sig));
  if (instance_ && (sig == SIGINT || sig == SIGTERM)) {
    instance_->shutdown();
  }
}

void LteServer::shutdown() {
  Logger::info("Shutting down server");
  running_ = false;
  if (listen_sock_ != -1) {
    close(listen_sock_);
    listen_sock_ = -1;
    Logger::debug("Listen socket closed");
  }
  if (mme_)
    mme_->stop();
}

void LteServer::handleClient(int client_fd) {
  Logger::info("New client connection, fd=" + std::to_string(client_fd));
  char buf[4096];
  std::string buffer;
  while (running_) {
    ssize_t n = recv(client_fd, buf, sizeof(buf) - 1, 0);
    if (n < 0) {
      Logger::error("recv error on fd=" + std::to_string(client_fd) + ": " +
                    strerror(errno));
      break;
    } else if (n == 0) {
      Logger::info("Client fd=" + std::to_string(client_fd) + " disconnected");
      break;
    }
    buf[n] = '\0';
    buffer += buf;
    Logger::debug("Received " + std::to_string(n) + " bytes, buffer now: '" +
                  buffer + "'");
    size_t pos;
    while ((pos = buffer.find('\n')) != std::string::npos) {
      std::string line = buffer.substr(0, pos);
      buffer.erase(0, pos + 1);
      if (line.empty())
        continue;
      Logger::info("Processing command from client " +
                   std::to_string(client_fd) + ": " + line);
      std::string response = mme_->processCommand(client_fd, line);
      Logger::info("Response to client " + std::to_string(client_fd) + ": " +
                   response);
      ssize_t sent = send(client_fd, response.c_str(), response.size(), 0);
      if (sent != (ssize_t)response.size()) {
        Logger::error("Failed to send full response to fd=" +
                      std::to_string(client_fd));
      } else {
        Logger::debug("Sent " + std::to_string(sent) + " bytes");
      }
    }
  }
  close(client_fd);
  Logger::info("Client fd=" + std::to_string(client_fd) +
               " handled and closed");
}

void LteServer::run() {
  Logger::info("LteServer::run() starting");
  struct sigaction sa;
  sa.sa_handler = signalHandler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGINT, &sa, nullptr);
  sigaction(SIGTERM, &sa, nullptr);

  listen_sock_ = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_sock_ < 0) {
    Logger::error("socket() failed: " + std::string(strerror(errno)));
    throw std::runtime_error("socket failed");
  }
  int opt = 1;
  setsockopt(listen_sock_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  struct sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(port_);
  if (bind(listen_sock_, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    Logger::error("bind() failed: " + std::string(strerror(errno)));
    throw std::runtime_error("bind failed");
  }
  if (listen(listen_sock_, 10) < 0) {
    Logger::error("listen() failed: " + std::string(strerror(errno)));
    throw std::runtime_error("listen failed");
  }
  Logger::info("Listening on port " + std::to_string(port_));

  mme_->start();
  running_ = true;
  Logger::info("Server running, waiting for connections...");

  while (running_) {
    int client_fd = accept(listen_sock_, nullptr, nullptr);
    if (client_fd < 0) {
      if (running_)
        Logger::error("accept() error: " + std::string(strerror(errno)));
      continue;
    }
    Logger::info("Accepted new client, fd=" + std::to_string(client_fd));
    pool_->enqueue([this, client_fd]() { handleClient(client_fd); });
  }
  Logger::info("Server main loop exited");
}
