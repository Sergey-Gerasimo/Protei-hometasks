#ifndef APP_H
#define APP_H

#include "application_data.h"
#include "config.h"
#include <functional>
#include <sstream>
#include <string>
#include <unordered_map>

class Application;

using CommandHandler = std::function<void(Application &, std::istringstream &)>;

class Application {
public:
  // Конструкторы
  explicit Application(const Config &conf);
  Application();
  Application(const std::string &address, int port, UserRole role, int index,
              const std::string &lib);
  int run();
  void main_loop();

  void add_command(const std::string &name, CommandHandler handler,
                   const std::string &description = "");

  // Доступ к зарегистрированным командам (для help и отладки)
  const std::unordered_map<std::string,
                           std::pair<CommandHandler, std::string>> &
  get_commands() const {
    return _commands;
  }

  void stop() { _is_run = false; }
  ApplicationData &data() { return _data; }
  const ApplicationData &data() const { return _data; }
  Config &config() { return _conf; }
  const Config &config() const { return _conf; }

  void fill_vector(std::istringstream &args);

private:
  Config _conf;
  ApplicationData _data;
  bool _is_run = true;

  std::unordered_map<std::string, std::pair<CommandHandler, std::string>>
      _commands;
};

#endif
