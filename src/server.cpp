#include <arpa/inet.h>
#include <iostream>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * Сервер ожидает подключения, принимает вектор из 4 чисел float,
 * умножает каждое на заданный скаляр (из аргументов или по умолчанию) и
 * отправляет результат обратно.
 *
 * Использование: ./server [port] [scalar]
 *   port  - номер порта (по умолчанию 1100)
 *   scalar - коэффициент умножения (по умолчанию 2.5)
 */

const short DEFAULT_PORT = 1100;
const float DEFAULT_SCALAR = 2.5f;

int main(int argc, char *argv[]) {
  short port = DEFAULT_PORT;
  float scalar = DEFAULT_SCALAR;

  // Разбор аргументов командной строки
  if (argc > 1) {
    port = static_cast<short>(atoi(argv[1]));
    if (port <= 0) {
      std::cerr << "Неверный порт: " << argv[1]
                << ". Используется порт по умолчанию " << DEFAULT_PORT
                << std::endl;
      port = DEFAULT_PORT;
    }
  }
  if (argc > 2) {
    scalar = atof(argv[2]);
    if (scalar == 0.0f && strcmp(argv[2], "0") != 0) {
      std::cerr << "Неверный скаляр: " << argv[2]
                << ". Используется скаляр по умолчанию " << DEFAULT_SCALAR
                << std::endl;
      scalar = DEFAULT_SCALAR;
    }
  }

  std::cout << "\n  Сервер запущен на порту " << port
            << ", коэффициент умножения: " << scalar << std::endl;

  struct sockaddr_in sockAddr;
  int sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (-1 == sock) {
    perror("ошибка при создании сокета");
    exit(EXIT_FAILURE);
  }
  std::cout << "  server socket:\t" << sock << std::endl;

  // Настройка адреса
  memset(&sockAddr, 0, sizeof(sockAddr));
  sockAddr.sin_family = PF_INET;
  sockAddr.sin_port = htons(port);
  sockAddr.sin_addr.s_addr = htonl(INADDR_ANY);

  // Привязка сокета
  int result = bind(sock, (struct sockaddr *)&sockAddr, sizeof(sockAddr));
  if (-1 == result) {
    perror("Ошибка: связывания");
    close(sock);
    exit(EXIT_FAILURE);
  }
  std::cout << "  server bind:\t" << result << std::endl;

  // Переход в режим ожидания подключений
  result = listen(sock, 10);
  if (-1 == result) {
    perror("Ошибка: прослушивания");
    close(sock);
    exit(EXIT_FAILURE);
  }
  std::cout << "  server listen:\n" << result << std::endl;

  // Принимаем одного клиента
  int client = accept(sock, nullptr, nullptr);
  if (client < 0) {
    perror("Ошибка: принятия");
    close(sock);
    exit(EXIT_FAILURE);
  }
  std::cout << "  server accept:\tto " << client << std::endl;

  // Принимаем вектор (4 числа float)
  float recvVector[4];
  int expectedBytes = sizeof(recvVector);
  int totalReceived = 0;
  while (totalReceived < expectedBytes) {
    int received = recv(client, (char *)recvVector + totalReceived,
                        expectedBytes - totalReceived, 0);
    if (received <= 0) {
      if (received == 0)
        std::cout << "  connection closed by peer\n";
      else
        perror("recv error");
      break;
    }
    totalReceived += received;
  }

  if (totalReceived == expectedBytes) {
    std::cout << "  server received vector: [";
    for (int i = 0; i < 4; ++i)
      std::cout << recvVector[i] << (i < 3 ? ", " : "");
    std::cout << "]" << std::endl;

    // Применяем преобразование (умножение на заданный скаляр)
    float resultVector[4];
    for (int i = 0; i < 4; ++i)
      resultVector[i] = recvVector[i] * scalar;

    // Отправляем результат
    int totalSent = 0;
    while (totalSent < expectedBytes) {
      int sent = send(client, (char *)resultVector + totalSent,
                      expectedBytes - totalSent, 0);
      if (sent <= 0) {
        perror("send error");
        break;
      }
      totalSent += sent;
    }
    if (totalSent == expectedBytes) {
      std::cout << "  server sent result: [";
      for (int i = 0; i < 4; ++i)
        std::cout << resultVector[i] << (i < 3 ? ", " : "");
      std::cout << "]" << std::endl;
    }
  }

  // Завершение соединения
  shutdown(client, SHUT_RDWR);
  std::cout << "  server shutdown:\tto " << client << std::endl;
  close(client);
  std::cout << "  server client close" << std::endl;
  close(sock);
  std::cout << "  server close\n\n";
  return 0;
}
