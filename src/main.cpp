#include "app.h"
#include "application_data.h"
#include "cmd_args.h"
#include "config.h"
#include "logger.h"
#include "server_client.h"
#include "utils.h"
#include <array>
#include <getopt.h>
#include <iostream>
#include <sstream>
#include <string>

// Программа принимает следующие параметры при запуске:
// - IP-адрес (указывается после фалага -a. Например -a 127.0.1.0)
// - Порт (указывается после флага -p. Например -p 8000)
// - Роль (указывается после флага -r. Например -r client)
// - Индекс (указывается после флага -i. Например -i 0)
// - Билиблиотека (указывается после флага -L. Например -L MyLib)

void cmd_help(Application &app, std::istringstream & /*args*/) {
  Logger::info("Команда help");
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
  Logger::info("Команда exit");
  app.stop();
  std::cout << "Прощай, дорогой друг!\n";
  Logger::info("Приложение завершено");
}

void cmd_show(Application &app, std::istringstream & /*args*/) {
  Logger::debug("Команда show");
  std::cout << app.data() << "\n";
}

void cmd_set_pseudo(Application &app, std::istringstream &args) {
  std::string pseudo;
  args >> pseudo;
  if (pseudo.empty()) {
    std::cout << "Использование: set_pseudo <имя>\n";
    Logger::warn("set_pseudo: не указан псевдоним");
    return;
  }
  try {
    app.data().set_pseudo(pseudo);
    std::cout << "Псевдоним " << app.data().get_pseudo()
              << " успешно установлен\n";
    Logger::info("Установлен псевдоним: " + pseudo);
  } catch (const std::exception &e) {
    std::cout << "Ошибка: " << e.what() << "\n";
    Logger::error("Ошибка set_pseudo: " + std::string(e.what()));
  }
}

void cmd_set_type(Application &app, std::istringstream &args) {
  std::string type_str;
  args >> type_str;
  try {
    VectorType type = map_type(type_str);
    app.data().set_type(type);
    std::cout << "Тип вектора успешно установлен: " << app.data().get_type()
              << "\n";
    Logger::info("Установлен тип вектора: " + type_str);
  } catch (const std::invalid_argument &e) {
    std::cout << "Ошибка: " << e.what() << "\n";
    Logger::error("Ошибка set_type: " + std::string(e.what()));
  }
}

void cmd_set_vector(Application &app, std::istringstream &args) {
  try {
    if (app.data().get_type() == VectorType::UNDEFINED) {
      std::cout << "Ошибка: Нельзя ввести вектор до указания его типа\n";
      Logger::warn("Попытка установить вектор без типа");
      return;
    }
    app.fill_vector(args);
    std::cout << "Вектор успешно установлен: ";
    app.data().print_vector(std::cout);
    std::cout << "\n";
    Logger::info("Установлен вектор");
  } catch (const std::exception &e) {
    std::cout << "Ошибка при установке вектора: " << e.what() << "\n";
    Logger::error("Ошибка set_vector: " + std::string(e.what()));
  }
}

void cmd_hello(Application &app, std::istringstream & /*args*/) {
  std::cout << "Привет, " << app.data().get_pseudo() << "!\n";
  Logger::debug("Команда hello для " + app.data().get_pseudo());
}

void cmd_send_to_server(Application &app, std::istringstream & /*args*/) {
  try {
    auto &data = app.data();
    if (data.get_type() == VectorType::UNDEFINED) {
      std::cout << "Ошибка: вектор не задан. Сначала задайте тип и вектор.\n";
      Logger::warn("send: вектор не задан");
      return;
    }

    const auto &conf = app.get_config();
    Logger::info("Отправка вектора на сервер " + conf.get_address() + ":" +
                 std::to_string(conf.get_port()));

    ServerClient client(conf.get_address(), conf.get_port());

    auto sendArray = data.to_float_array();
    std::cout << "Отправлен вектор (float): [";
    for (int i = 0; i < 4; ++i)
      std::cout << sendArray[i] << (i < 3 ? ", " : "");
    std::cout << "]" << std::endl;

    auto recvArray = client.process(sendArray);

    std::cout << "Получен результат (float): [";
    for (int i = 0; i < 4; ++i)
      std::cout << recvArray[i] << (i < 3 ? ", " : "");
    std::cout << "]" << std::endl;

    data.set_vector(recvArray);
    std::cout << "Вектор обновлён (в исходном типе): ";
    data.print_vector(std::cout);
    std::cout << std::endl;

    Logger::info("Вектор успешно обработан сервером и сохранён");

  } catch (const ServerClientError &e) {
    std::cout << "Ошибка при работе с сервером: " << e.what() << std::endl;
    Logger::error("Ошибка при работе с сервером: " + std::string(e.what()));
  } catch (const std::exception &e) {
    std::cout << "Ошибка: " << e.what() << std::endl;
    Logger::error("Ошибка в send: " + std::string(e.what()));
  }
}

int main(int argc, char *argv[]) {
  Config conf;
  try {
    conf = load_from_params(argc, argv);
  } catch (const std::exception &e) {
    std::cerr << "Ошибка загрузки конфигурации: " << e.what() << std::endl;
    return 1;
  }

  if (!conf.get_log_file().empty()) {
    Logger::init(LogLevel::NONE, // консоль отключена
                 LogLevel::INFO, // в файл пишем INFO и выше
                 conf.get_log_file());
    Logger::info("Приложение запущено, лог-файл: " + conf.get_log_file());
  } else {
    Logger::init(LogLevel::NONE, LogLevel::NONE, "");
  }

  Application app(conf);
  Logger::info("Конфигурация загружена");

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

  Logger::info("Команды зарегистрированы, запуск главного цикла");

  int result = app.run();

  Logger::shutdown(); // закрываем файл лога, если он был открыт
  return result;
}
