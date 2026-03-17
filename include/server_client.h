#ifndef SERVER_CLIENT
#define SERVER_CLIENT

#include <array>
#include <stdexcept>
#include <string>

class ServerClientError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class ServerClient {
public:
  ServerClient(const std::string &address, int port);
  ~ServerClient();

  ServerClient(const ServerClient &) = delete;
  ServerClient &operator=(const ServerClient &) = delete;

  void connect();

  std::array<float, 4> process(const std::array<float, 4> &input);

  void disconnect();

  bool isConnected() const { return sock_ != -1; }

private:
  std::string address_;
  int port_;
  int sock_;

  void checkConnected() const;
  void sendAll(const char *data, size_t size);
  void recvAll(char *data, size_t size);
};

#endif
