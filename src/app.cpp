#include "app.h"
#include "application_data.h"
#include "utils.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

constexpr uint32_t HASH_SET_PSEUDO = hash_djb2("set_pseudo");
constexpr uint32_t HASH_SET_TYPE = hash_djb2("set_type");
constexpr uint32_t HASH_SET_VECTOR = hash_djb2("set_vector");
constexpr uint32_t HASH_SHOW = hash_djb2("show");
constexpr uint32_t HASH_HELP = hash_djb2("help");
constexpr uint32_t HASH_EXIT = hash_djb2("exit");

void Application::_help() {
  std::cout << "Скорая помощь!\n"
            << "Система команд: \n"
            << "\texit - команда выхода\n"
            << "\thelp - команда вывода справочника\n"
            << "\tshow - команда отображения состояния прложения(то что ввели "
               "пользователи)\n"
            << "\tset_pseudo [имя] - установка псевдонима\n"
            << "\tset_type [тип] - установка типа вектора\n"
            << "\tset_vector [заничение типа] [заничение типа] [заничение "
               "типа] [заничение типа] - ввод вектора\n";
}

void Application::_exit() {
  this->_is_run = false;
  std::cout << "Прощай, дорогой друг!\n";
}

void Application::_set_pseudo(std::string pseudo) {
  this->_data.set_pseudo(pseudo);
}

void Application::_show() { std::cout << this->_data; }

void Application::_set_type(VectorType type) { this->_data.set_type(type); }

void _scan_floats(float &a, float &b, float &c, float &d,
                  std::istringstream &args) {
  args >> a >> b >> c >> d;
}

void _scan_ints(int &a, int &b, int &c, int &d, std::istringstream &args) {
  args >> a >> b >> c >> d;
}

void _scan_chars(char &a, char &b, char &c, char &d, std::istringstream &args) {
  args >> a >> b >> c >> d;
}

void Application::_fill_vector(std::istringstream &args) {
  float _fa, _fb, _fc, _fd;
  char _ca, _cb, _cc, _cd;
  int _ia, _ib, _ic, _id;

  VectorType _current_vector_type = this->_data.get_type();
  _current_vector_type = this->_data.get_type();
  switch (_current_vector_type) {
  case VectorType::CHAR:
    _scan_chars(_ca, _cb, _cc, _cd, args);
    this->_data.set_vector(_ca, _cb, _cc, _cd);
    break;

  case VectorType::INT:
    _scan_ints(_ia, _ib, _ic, _id, args);
    this->_data.set_vector(_ia, _ib, _ic, _id);
    break;

  case VectorType::FLOAT:
    _scan_floats(_fa, _fb, _fc, _fd, args);
    this->_data.set_vector(_fa, _fb, _fc, _fd);
    break;

  case VectorType::UNDEFINED:
    throw std::logic_error("Ошибка: Нельзя ввести вектор до указания его типа");
    break;
  }
}

void Application::_parce_command(std::string cmd, std::istringstream &args) {

  cmd = to_lower(cmd);
  std::string _pseudo;
  std::string _type;
  VectorType _current_vector_type = VectorType::UNDEFINED;

  uint32_t hash_command = hash_djb2(cmd.c_str());
  switch (hash_command) {
  case HASH_SET_VECTOR:

    if (this->_data.get_type() == VectorType::UNDEFINED) {
      std::cout << "Ошибка: Нельзя ввести вектор до указания его типа\n";
      break;
    }

    this->_fill_vector(args);
    std::cout << "Векто успешно установлен: ";
    this->_data.print_vector(std::cout);
    std::cout << "\n";
    break;

  case HASH_SET_TYPE:
    try {
      args >> _type;
      _current_vector_type = map_type(_type);
      this->_set_type(_current_vector_type);
      std::cout << "Тип вектора успешно установлен: " << this->_data.get_type()
                << "\n";

    } catch (const std::invalid_argument &e) {
      std::cout << "Ошибка: " << e.what() << "\n";
    } catch (const std::exception &e) {
      std::cout << "Непредвиденная ошибка: " << e.what() << "\n";
    }

    break;

  case HASH_SET_PSEUDO:
    try {
      args >> _pseudo;
      this->_set_pseudo(_pseudo);
      std::cout << "Псевдоним " << this->_data.get_pseudo()
                << " успешно установлен\n";
    } catch (const std::invalid_argument &e) {
      std::cout << "Ошибка: " << e.what() << "\n";
    } catch (const std::exception &e) {
      std::cout << "Непредвиденная ошибка: " << e.what() << "\n";
    }

    break;

  case HASH_SHOW:
    this->_show();
    break;

  case HASH_HELP:
    this->_help();
    break;

  case HASH_EXIT:
    this->_exit();
    break;

  default:
    break;
  }
}

void Application::main_loop() {
  std::string line;
  this->_is_run = true;

  while (this->_is_run) {
    std::cout << "> ";
    std::getline(std::cin, line);
    if (line.empty()) {
      continue;
    }

    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;
    cmd = to_lower(cmd);

    this->_parce_command(cmd, iss);
  }
}

int Application::run() {
  std::cout << this->_conf;
  this->main_loop();

  return 0;
};
