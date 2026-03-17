#include "app.h"
#include "application_data.h"
#include "config.h"
#include <array>
#include <getopt.h>
#include <iostream>
#include <sstream>

#include <arpa/inet.h>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

// Программа принимает следующие параметры при запуске:
// - IP-адрес (указывается после фалага -a. Например -a 127.0.1.0)
// - Порт (указывается после флага -p. Например -p 8000)
// - Роль (указывается после флага -r. Например -r client)
// - Индекс (указывается после флага -i. Например -i 0)
// - Билиблиотека (указывается после флага -L. Например -L MyLib)

// Обработчики команд
void cmd_help(Application &app, std::istringstream & /*args*/) {
  std::cout << "Доступные команды:\n";
  for (const auto &[name, pair] : app.get_commands()) {
    const auto &description = pair.second;
    std::cout << "  " << name;
    if (!description.empty()) {
      std::cout << " - " << description;
    }
    std::cout << "\n";
  }
}

void cmd_exit(Application &app, std::istringstream & /*args*/) {
  app.stop();
  std::cout << "Прощай, дорогой друг!\n";
}

void cmd_show(Application &app, std::istringstream & /*args*/) {
  std::cout << app.data();
}

void cmd_set_pseudo(Application &app, std::istringstream &args) {
  std::string pseudo;
  args >> pseudo;
  if (pseudo.empty()) {
    std::cout << "Использование: set_pseudo <имя>\n";
    return;
  }
  app.data().set_pseudo(pseudo);
  std::cout << "Псевдоним " << app.data().get_pseudo()
            << " успешно установлен\n";
}

void cmd_set_type(Application &app, std::istringstream &args) {
  std::string type_str;
  args >> type_str;
  try {
    VectorType type = map_type(type_str);
    app.data().set_type(type);
    std::cout << "Тип вектора успешно установлен: " << app.data().get_type()
              << "\n";
  } catch (const std::invalid_argument &e) {
    std::cout << "Ошибка: " << e.what() << "\n";
  }
}

void cmd_set_vector(Application &app, std::istringstream &args) {
  try {
    if (app.data().get_type() == VectorType::UNDEFINED) {
      std::cout << "Ошибка: Нельзя ввести вектор до указания его типа\n";
      return;
    }
    app.fill_vector(args);
    std::cout << "Вектор успешно установлен: ";
    app.data().print_vector(std::cout);
    std::cout << "\n";
  } catch (const std::exception &e) {
    std::cout << "Ошибка при установке вектора: " << e.what() << "\n";
  }
}

void cmd_hello(Application &app, std::istringstream & /*args*/) {
  std::cout << "Привет, " << app.data().get_pseudo() << "!\n";
}

// Новая команда: отправка вектора на сервер
void cmd_send_to_server(Application &app, std::istringstream & /*args*/) {
  try {
    auto &data = app.data();
    if (data.get_type() == VectorType::UNDEFINED) {
      std::cout << "Ошибка: вектор не задан. Сначала задайте тип и вектор.\n";
      return;
    }

    const auto &conf = app.get_config();
    std::string address = conf.get_address();
    int port = conf.get_port();

    int sock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0) {
      perror("socket creation failed");
      return;
    }

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = PF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(PF_INET, address.c_str(), &serverAddr.sin_addr) <= 0) {
      perror("inet_pton failed");
      close(sock);
      return;
    }

    if (connect(sock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
      perror("connect failed");
      close(sock);
      return;
    }

    std::cout << "Подключено к серверу " << address << ":" << port << std::endl;

    auto sendArray = data.to_float_array();
    int expectedBytes = sizeof(sendArray);
    int totalSent = 0;
    while (totalSent < expectedBytes) {
      int sent = send(sock, (char *)sendArray.data() + totalSent,
                      expectedBytes - totalSent, 0);
      if (sent <= 0) {
        perror("send error");
        close(sock);
        return;
      }
      totalSent += sent;
    }

    std::cout << "Отправлен вектор: [";
    for (int i = 0; i < 4; ++i)
      std::cout << sendArray[i] << (i < 3 ? ", " : "");
    std::cout << "]" << std::endl;

    std::array<float, 4> recvArray;
    int totalReceived = 0;
    while (totalReceived < expectedBytes) {
      int received = recv(sock, (char *)recvArray.data() + totalReceived,
                          expectedBytes - totalReceived, 0);
      if (received <= 0) {
        if (received == 0)
          std::cout << "Соединение закрыто сервером\n";
        else
          perror("recv error");
        close(sock);
        return;
      }
      totalReceived += received;
    }

    std::cout << "Получен результат: [";
    for (int i = 0; i < 4; ++i)
      std::cout << recvArray[i] << (i < 3 ? ", " : "");
    std::cout << "]" << std::endl;

    shutdown(sock, SHUT_RDWR);
    close(sock);

  } catch (const std::exception &e) {
    std::cout << "Ошибка при отправке на сервер: " << e.what() << std::endl;
  }
}

int main(int argc, char *argv[]) {
  Config conf = load_from_params(argc, argv);
  Application app(conf);

  // Регистрация команд
  app.add_command("help", cmd_help, "Показать эту справку");
  app.add_command("exit", cmd_exit, "Выйти из приложения");
  app.add_command("quit", cmd_exit, "Выйти из приложения (синоним exit)");
  app.add_command("show", cmd_show, "Показать текущее состояние");
  app.add_command("set_pseudo", cmd_set_pseudo,
                  "Установить псевдоним (set_pseudo <имя>)");
  app.add_command("set_type", cmd_set_type,
                  "Установить тип вектора (set_type [int|float|char])");
  app.add_command(
      "set_vector", cmd_set_vector,
      "Задать вектор из четырёх значений (set_vector <a> <b> <c> <d>)");
  app.add_command("hello", cmd_hello, "Поздороваться");
  app.add_command("send", cmd_send_to_server,
                  "Отправить текущий вектор на сервер и получить результат");

  return app.run();
}
