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
  static void _help();
  void _exit();
  void _show() const;
  void _set_pseudo(const std::string &pseudo);
  void _set_type(VectorType type);
  void _fill_vector(std::istringstream &args);

public:
  int run();
  void main_loop();
  explicit Application(const Config &conf) : _conf(conf) {}
  Application() : _conf(Config()) {};
  Application(const std::string &address, int port, UserRole role, int index,
              const std::string &lib)
      : _conf(Config(address, port, role, index, lib)) {};
};

#endif
