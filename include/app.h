#ifndef APP_H
#define APP_H

#include "application_data.h"
#include "config.h"
#include <functional>
#include <sstream>
#include <unordered_map>

class Application;

using CommandHandler = std::function<void(Application &, std::istringstream &)>;

class Application {
public:
  explicit Application(const Config &conf);
  Application();
  Application(const std::string &address, int port, UserRole role, int index,
              const std::string &lib);

  void add_command(const std::string &name, CommandHandler handler,
                   const std::string &description = "");
  const auto &get_commands() const { return _commands; }

  void fill_vector(std::istringstream &args);
  void main_loop();
  int run();
  void stop() { _is_run = false; }

  ApplicationData &data() { return _data; }
  const ApplicationData &data() const { return _data; }

  const Config &get_config() const { return _conf; } // добавлено

private:
  Config _conf;
  ApplicationData _data;
  bool _is_run = false;
  std::unordered_map<std::string, std::pair<CommandHandler, std::string>>
      _commands;
};

#endif
