#pragma once

#include "enb.h"
#include "hlr_vlr.h"
#include "mme.h"
#include "thread_pool.h"
#include <atomic>
#include <memory>
#include <vector>

class LteServer {
public:
  LteServer(int port, const std::string &enb_config_file);
  ~LteServer();
  void run();
  void shutdown();

private:
  int port_;
  std::unique_ptr<ThreadPool> pool_;
  std::vector<std::shared_ptr<ENodeB>> enbs_;
  HLR_VLR hlr_;
  std::unique_ptr<MME> mme_;
  int listen_sock_;
  std::atomic<bool> running_;
  static LteServer *instance_;
  static void signalHandler(int sig);
  void loadEnbConfig(const std::string &filename);
  void handleClient(int client_fd);
};
