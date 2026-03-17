#include "server_client.h"
#include <arpa/inet.h>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

ServerClient::ServerClient(const std::string &address, int port)
    : address_(address), port_(port), sock_(-1) {}

ServerClient::~ServerClient() {
  if (sock_ != -1) {
    disconnect();
  }
}

void ServerClient::connect() {
  if (isConnected())
    return;

  sock_ = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock_ < 0) {
    throw ServerClientError("socket creation failed: " +
                            std::string(strerror(errno)));
  }

  struct sockaddr_in serverAddr;
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = PF_INET;
  serverAddr.sin_port = htons(port_);

  if (inet_pton(PF_INET, address_.c_str(), &serverAddr.sin_addr) <= 0) {
    close(sock_);
    sock_ = -1;
    throw ServerClientError("inet_pton failed: " +
                            std::string(strerror(errno)));
  }

  if (::connect(sock_, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) <
      0) {
    close(sock_);
    sock_ = -1;
    throw ServerClientError("connect failed: " + std::string(strerror(errno)));
  }
}

void ServerClient::disconnect() {
  if (sock_ != -1) {
    shutdown(sock_, SHUT_RDWR);
    close(sock_);
    sock_ = -1;
  }
}

void ServerClient::checkConnected() const {
  if (!isConnected()) {
    throw ServerClientError("Not connected to server");
  }
}

void ServerClient::sendAll(const char *data, size_t size) {
  size_t sent = 0;
  while (sent < size) {
    ssize_t result = send(sock_, data + sent, size - sent, 0);
    if (result <= 0) {
      throw ServerClientError("send failed: " + std::string(strerror(errno)));
    }
    sent += result;
  }
}

void ServerClient::recvAll(char *data, size_t size) {
  size_t received = 0;
  while (received < size) {
    ssize_t result = recv(sock_, data + received, size - received, 0);
    if (result <= 0) {
      if (result == 0)
        throw ServerClientError("connection closed by peer");
      else
        throw ServerClientError("recv failed: " + std::string(strerror(errno)));
    }
    received += result;
  }
}

std::array<float, 4> ServerClient::process(const std::array<float, 4> &input) {
  if (!isConnected()) {
    connect();
  }

  sendAll(reinterpret_cast<const char *>(input.data()), sizeof(input));

  std::array<float, 4> output;
  recvAll(reinterpret_cast<char *>(output.data()), sizeof(output));

  return output;
}
