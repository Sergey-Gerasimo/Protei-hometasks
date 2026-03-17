/*
 * Сервер ожидает подключения, принимает вектор из 4 чисел float,
 * умножает каждое на заданный скаляр и отправляет результат обратно.
 * Работает в цикле, обрабатывая множество клиентов.
 */

#include <arpa/inet.h>
#include <iostream>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

const short DEFAULT_PORT = 1100;
const float DEFAULT_SCALAR = 2.5f;

int main(int argc, char *argv[]) {
  short port = DEFAULT_PORT;
  float scalar = DEFAULT_SCALAR;

  if (argc > 1) {
    port = static_cast<short>(atoi(argv[1]));
    if (port <= 0) {
      std::cerr << "Неверный порт, используется порт по умолчанию "
                << DEFAULT_PORT << std::endl;
      port = DEFAULT_PORT;
    }
  }
  if (argc > 2) {
    scalar = atof(argv[2]);
    if (scalar == 0.0f && strcmp(argv[2], "0") != 0) {
      std::cerr << "Неверный скаляр, используется значение по умолчанию "
                << DEFAULT_SCALAR << std::endl;
      scalar = DEFAULT_SCALAR;
    }
  }

  std::cout << "\nСервер запущен на порту " << port
            << ", коэффициент умножения: " << scalar << std::endl;

  int serverSock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (-1 == serverSock) {
    perror("socket");
    exit(EXIT_FAILURE);
  }

  struct sockaddr_in serverAddr;
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = PF_INET;
  serverAddr.sin_port = htons(port);
  serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) <
      0) {
    perror("bind");
    close(serverSock);
    exit(EXIT_FAILURE);
  }

  if (listen(serverSock, 10) < 0) {
    perror("listen");
    close(serverSock);
    exit(EXIT_FAILURE);
  }

  while (true) {
    std::cout << "\nОжидание подключения...\n";
    int clientSock = accept(serverSock, nullptr, nullptr);
    if (clientSock < 0) {
      perror("accept");
      continue;
    }
    std::cout << "Клиент подключился. Сокет: " << clientSock << std::endl;

    float recvVector[4];
    int expectedBytes = sizeof(recvVector);
    int totalReceived = 0;
    while (totalReceived < expectedBytes) {
      int received = recv(clientSock, (char *)recvVector + totalReceived,
                          expectedBytes - totalReceived, 0);
      if (received <= 0) {
        if (received == 0)
          std::cout << "Клиент закрыл соединение.\n";
        else
          perror("recv");
        break;
      }
      totalReceived += received;
    }

    if (totalReceived == expectedBytes) {
      std::cout << "Получен вектор: [";
      for (int i = 0; i < 4; ++i)
        std::cout << recvVector[i] << (i < 3 ? ", " : "");
      std::cout << "]" << std::endl;

      float resultVector[4];
      for (int i = 0; i < 4; ++i)
        resultVector[i] = recvVector[i] * scalar;

      int totalSent = 0;
      while (totalSent < expectedBytes) {
        int sent = send(clientSock, (char *)resultVector + totalSent,
                        expectedBytes - totalSent, 0);
        if (sent <= 0) {
          perror("send");
          break;
        }
        totalSent += sent;
      }
      if (totalSent == expectedBytes) {
        std::cout << "Отправлен результат: [";
        for (int i = 0; i < 4; ++i)
          std::cout << resultVector[i] << (i < 3 ? ", " : "");
        std::cout << "]" << std::endl;
      }
    }

    close(clientSock);
    std::cout << "Соединение с клиентом закрыто.\n";
  }

  close(serverSock); // никогда не достигнется, но для порядка
  return 0;
}
