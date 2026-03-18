#include "server.h"
#include <arpa/inet.h>
#include <cstring>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

Server *Server::instance_ = nullptr;

Server::Server(int port, RequestHandler handler, LogLevel consoleLevel,
               LogLevel fileLevel, const std::string &logFile)
    : port_(port), handler_(handler), serverSock_(-1), running_(false) {
  Logger::init(consoleLevel, fileLevel, logFile);
  instance_ = this;
}

Server::~Server() {
  if (serverSock_ != -1)
    close(serverSock_);
  Logger::shutdown();
}

void Server::signalHandler(int signum) {
  if (instance_ && (signum == SIGINT || signum == SIGTERM)) {
    instance_->shutdown();
  }
}

void Server::shutdown() { running_ = false; }

void Server::run() {
  // Установка обработчиков сигналов
  struct sigaction sa;
  sa.sa_handler = signalHandler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGINT, &sa, nullptr) == -1) {
    Logger::error("Не удалось установить обработчик SIGINT");
  }
  if (sigaction(SIGTERM, &sa, nullptr) == -1) {
    Logger::error("Не удалось установить обработчик SIGTERM");
  }

  Logger::info("Сервер запускается на порту " + std::to_string(port_));

  serverSock_ = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (serverSock_ == -1) {
    Logger::error("Ошибка при создании сокета: " +
                  std::string(strerror(errno)));
    return;
  }
  Logger::debug("Сокет создан: " + std::to_string(serverSock_));

  int opt = 1;
  setsockopt(serverSock_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in serverAddr;
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = PF_INET;
  serverAddr.sin_port = htons(port_);
  serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(serverSock_, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) <
      0) {
    Logger::error("Ошибка bind: " + std::string(strerror(errno)));
    close(serverSock_);
    serverSock_ = -1;
    return;
  }
  Logger::debug("Bind успешен");

  if (listen(serverSock_, 10) < 0) {
    Logger::error("Ошибка listen: " + std::string(strerror(errno)));
    close(serverSock_);
    serverSock_ = -1;
    return;
  }
  Logger::info("Сервер слушает порт " + std::to_string(port_));

  running_ = true;
  Logger::info("Ожидание подключений...");

  while (running_) {
    int clientSock = accept(serverSock_, nullptr, nullptr);
    if (clientSock < 0) {
      if (errno == EINTR) {
        // Сигнал прервал accept — просто продолжаем цикл (проверим running)
        continue;
      }
      Logger::error("Ошибка accept: " + std::string(strerror(errno)));
      continue;
    }

    Logger::info("Клиент подключился, сокет: " + std::to_string(clientSock));

    float recvVector[4];
    int expectedBytes = sizeof(recvVector);
    int totalReceived = 0;
    while (totalReceived < expectedBytes && running_) {
      int received = recv(clientSock, (char *)recvVector + totalReceived,
                          expectedBytes - totalReceived, 0);
      if (received <= 0) {
        if (received == 0)
          Logger::warn("Клиент закрыл соединение при получении данных");
        else
          Logger::error("Ошибка recv: " + std::string(strerror(errno)));
        break;
      }
      totalReceived += received;
    }

    if (totalReceived == expectedBytes && running_) {
      std::string vecStr = "[";
      for (int i = 0; i < 4; ++i) {
        vecStr += std::to_string(recvVector[i]);
        if (i < 3)
          vecStr += ", ";
      }
      vecStr += "]";
      Logger::info("Получен вектор: " + vecStr);

      // Преобразуем в std::array для передачи в обработчик
      std::array<float, 4> input;
      std::copy(recvVector, recvVector + 4, input.begin());
      std::array<float, 4> output = handler_(input);

      float resultVector[4];
      std::copy(output.begin(), output.end(), resultVector);

      int totalSent = 0;
      while (totalSent < expectedBytes && running_) {
        int sent = send(clientSock, (char *)resultVector + totalSent,
                        expectedBytes - totalSent, 0);
        if (sent <= 0) {
          Logger::error("Ошибка send: " + std::string(strerror(errno)));
          break;
        }
        totalSent += sent;
      }
      if (totalSent == expectedBytes && running_) {
        std::string resStr = "[";
        for (int i = 0; i < 4; ++i) {
          resStr += std::to_string(resultVector[i]);
          if (i < 3)
            resStr += ", ";
        }
        resStr += "]";
        Logger::info("Отправлен результат: " + resStr);
      }
    }

    close(clientSock);
    Logger::info("Соединение с клиентом закрыто");

    if (running_) {
      Logger::info("Ожидание подключений...");
    }
  }

  Logger::info("Сервер завершает работу...");
  close(serverSock_);
  serverSock_ = -1;
}
