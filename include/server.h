#ifndef SERVER_H
#define SERVER_H

#include "logger.h"
#include <array>
#include <atomic>
#include <functional>
#include <string>

class Server {
public:
  // Тип обработчика: принимает массив из 4 float, возвращает обработанный
  // массив
  using RequestHandler =
      std::function<std::array<float, 4>(const std::array<float, 4> &)>;

  /**
   * Конструктор сервера
   * @param port          Порт для прослушивания
   * @param handler       Функция-обработчик запросов
   * @param consoleLevel  Уровень логирования в консоль
   * @param fileLevel     Уровень логирования в файл
   * @param logFile       Имя файла лога
   */
  Server(int port, RequestHandler handler,
         LogLevel consoleLevel = LogLevel::INFO,
         LogLevel fileLevel = LogLevel::DEBUG,
         const std::string &logFile = "server.log");

  ~Server();

  // Запуск основного цикла обработки (блокирующий)
  void run();

  // Запрос на остановку (вызывается из обработчика сигналов)
  void shutdown();

private:
  int port_;
  RequestHandler handler_;
  int serverSock_;
  std::atomic<bool> running_;

  static Server *instance_; // для доступа из статического обработчика сигналов
  static void signalHandler(int signum); // обработчик SIGINT/SIGTERM
};

#endif
