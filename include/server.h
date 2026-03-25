#pragma once

#include "logger.h"
#include "thread_pool.h"
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <string>

class Server {
public:
  using RequestHandler =
      std::function<std::array<float, 4>(const std::array<float, 4> &)>;

  Server(int port, RequestHandler handler,
         LogLevel consoleLevel = LogLevel::INFO,
         LogLevel fileLevel = LogLevel::DEBUG,
         const std::string &logFile = "server.log");
  ~Server();

  void run();
  void shutdown();

private:
  int port_;
  RequestHandler handler_;
  int serverSock_;
  std::atomic<bool> running_;

  static Server *instance_;
  static void signalHandler(int signum);

  std::unique_ptr<ThreadPool> pool_;
};
