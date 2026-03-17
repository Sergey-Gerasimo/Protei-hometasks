#include "app.h"
#include "config.h"
#include <getopt.h>

// Программа принимает следующие параметры при запуске:
// - IP-адрес (указывается после фалага -a. Например -a 127.0.1.0)
// - Порт (указывается после флага -p. Например -p 8000)
// - Роль (указывается после флага -r. Например -r client)
// - Индекс (указывается после флага -i. Например -i 0)
// - Билиблиотека (указывается после флага -L. Например -L MyLib)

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

// Дополнительная команда для примера (можно добавить свои)
void cmd_hello(Application &app, std::istringstream & /*args*/) {
  std::cout << "Привет, " << app.data().get_pseudo() << "!\n";
}

int main(int argc, char *argv[]) {
  Config conf = load_from_params(argc, argv);
  Application app(conf);

  // Регистрация команд с описаниями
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

  return app.run();
}
