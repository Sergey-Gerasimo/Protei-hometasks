#ifndef APP_H
#define APP_H

#include "application_data.h"
#include "config.h"

class Application {
  // Класс приложения.
  // Основная задача - конфигурация и запуск консолького приложения.
private:
  Config _conf;
  ApplicationData _data;

  bool _is_run = true;
  void _parce_command(std::string cmd, std::istringstream &args);
  void _help();
  void _exit();
  void _show();
  void _set_pseudo(std::string pseudo);
  void _set_type(VectorType type);
  void _fill_vector(std::istringstream &args);

public:
  int run();
  void main_loop();
  Application(Config conf) : _conf(conf) {};
  Application() : _conf(Config()) {};
  Application(std::string address, int port, UserRole role, int index,
              std::string lib)
      : _conf(Config(address, port, role, index, lib)) {};
};

#endif
