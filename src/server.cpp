/*
 * Сервер
 * Использование: ./server [port] [scalar] [log_file] [console_level]
 * [file_level]
 *
 * Обрабатывает сигналы SIGINT и SIGTERM для graceful shutdown.
 * При получении сигнала завершает работу после текущего клиента.
 */

#include "logger.h"
#include <arpa/inet.h>
#include <atomic>
#include <cstdlib>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

const short DEFAULT_PORT = 1100;
const float DEFAULT_SCALAR = 2.5f;
const std::string DEFAULT_LOG_FILE = "server.log";
const std::string DEFAULT_CONSOLE_LEVEL = "info";
const std::string DEFAULT_FILE_LEVEL = "debug";

std::atomic<bool> running(true);

void signal_handler(int signum) {
  if (signum == SIGINT || signum == SIGTERM) {
    running = false;
  }
}

LogLevel parseLevel(const std::string &s) {
  std::string lower = s;
  for (char &c : lower)
    c = tolower(c);
  if (lower == "debug")
    return LogLevel::DEBUG;
  if (lower == "info")
    return LogLevel::INFO;
  if (lower == "warn" || lower == "warning")
    return LogLevel::WARN;
  if (lower == "error")
    return LogLevel::ERROR;
  return LogLevel::INFO; // по умолчанию
}

int main(int argc, char *argv[]) {
  short port = DEFAULT_PORT;
  float scalar = DEFAULT_SCALAR;
  std::string logFile = DEFAULT_LOG_FILE;
  std::string consoleLevelStr = DEFAULT_CONSOLE_LEVEL;
  std::string fileLevelStr = DEFAULT_FILE_LEVEL;

  if (argc > 1)
    port = static_cast<short>(atoi(argv[1]));
  if (argc > 2)
    scalar = atof(argv[2]);
  if (argc > 3)
    logFile = argv[3];
  if (argc > 4)
    consoleLevelStr = argv[4];
  if (argc > 5)
    fileLevelStr = argv[5];

  LogLevel consoleLevel = parseLevel(consoleLevelStr);
  LogLevel fileLevel = parseLevel(fileLevelStr);

  Logger::init(consoleLevel, fileLevel, logFile);

  struct sigaction sa;
  sa.sa_handler = signal_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGINT, &sa, nullptr) == -1) {
    Logger::error("Не удалось установить обработчик SIGINT");
  }
  if (sigaction(SIGTERM, &sa, nullptr) == -1) {
    Logger::error("Не удалось установить обработчик SIGTERM");
  }

  Logger::info("Сервер запускается на порту " + std::to_string(port) +
               ", коэффициент умножения: " + std::to_string(scalar));
  Logger::debug("Уровень логирования: консоль=" + consoleLevelStr +
                ", файл=" + fileLevelStr);

  int serverSock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (-1 == serverSock) {
    Logger::error("Ошибка при создании сокета: " +
                  std::string(strerror(errno)));
    return EXIT_FAILURE;
  }
  Logger::debug("Сокет создан: " + std::to_string(serverSock));

  int opt = 1;
  if (setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    Logger::warn("Не удалось установить SO_REUSEADDR");
  }

  struct sockaddr_in serverAddr;
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = PF_INET;
  serverAddr.sin_port = htons(port);
  serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) <
      0) {
    Logger::error("Ошибка bind: " + std::string(strerror(errno)));
    close(serverSock);
    return EXIT_FAILURE;
  }
  Logger::debug("Bind успешен");

  if (listen(serverSock, 10) < 0) {
    Logger::error("Ошибка listen: " + std::string(strerror(errno)));
    close(serverSock);
    return EXIT_FAILURE;
  }
  Logger::info("Сервер слушает порт " + std::to_string(port));

  Logger::info("Ожидание подключений...");

  while (running) {
    int clientSock = accept(serverSock, nullptr, nullptr);
    if (clientSock < 0) {
      if (errno == EINTR) {
        continue;
      }
      Logger::error("Ошибка accept: " + std::string(strerror(errno)));
      continue;
    }

    Logger::info("Клиент подключился, сокет: " + std::to_string(clientSock));

    float recvVector[4];
    int expectedBytes = sizeof(recvVector);
    int totalReceived = 0;
    while (totalReceived < expectedBytes && running) {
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

    if (totalReceived == expectedBytes && running) {
      std::string vecStr = "[";
      for (int i = 0; i < 4; ++i) {
        vecStr += std::to_string(recvVector[i]);
        if (i < 3)
          vecStr += ", ";
      }
      vecStr += "]";
      Logger::info("Получен вектор: " + vecStr);

      float resultVector[4];
      for (int i = 0; i < 4; ++i)
        resultVector[i] = recvVector[i] * scalar;

      int totalSent = 0;
      while (totalSent < expectedBytes && running) {
        int sent = send(clientSock, (char *)resultVector + totalSent,
                        expectedBytes - totalSent, 0);
        if (sent <= 0) {
          Logger::error("Ошибка send: " + std::string(strerror(errno)));
          break;
        }
        totalSent += sent;
      }
      if (totalSent == expectedBytes && running) {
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

    if (running) {
      Logger::info("Ожидание подключений...");
    }
  }

  Logger::info("Сервер завершает работу...");
  close(serverSock);
  Logger::shutdown();
  return 0;
}
