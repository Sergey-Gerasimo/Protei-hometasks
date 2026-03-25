#include "cmd_args.h"
#include "config.h"
#include "utils.h"
#include <getopt.h>

UserRole map_role(const std::string &role) {
  std::string upperRole = to_upper(role);
  auto it = ROLE_MAP.find(upperRole);
  if (it == ROLE_MAP.end()) {
    throw std::invalid_argument("Неизвестная роль: " + role);
  }
  return it->second;
}

void usage(const char *progname) {
  std::cerr << "Использование: " << progname << " [опции]\n"
            << "Опции:\n"
            << "  -a <адрес>     IP-адрес (по умолчанию 127.0.0.1)\n"
            << "  -p <порт>      Порт (по умолчанию 5555)\n"
            << "  -r <роль>      Роль: USER, ADMIN (по умолчанию USER)\n"
            << "  -i <индекс>    Индекс (по умолчанию 0)\n"
            << "  -L <библиотека> Библиотека (по умолчанию mylib)\n"
            << "  -l <лог-файл>  Файл для логирования (необязательно)\n";
}

Config load_from_params(int argc, char **argv) {
  Config conf;
  int opt;
  while ((opt = getopt(argc, argv, "a:p:r:i:L:l:")) != -1) {
    switch (opt) {
    case 'a':
      conf.set_address(optarg);
      break;
    case 'p':
      conf.set_port(std::stoi(optarg));
      break;
    case 'r':
      conf.set_role(map_role(optarg));
      break;
    case 'i':
      conf.set_index(std::stoi(optarg));
      break;
    case 'L':
      conf.set_lib(optarg);
      break;
    case 'l':
      conf.set_log_file(optarg);
      break;
    default:
      usage(argv[0]);
      std::string unknown = argv[optind - 1];
      throw std::invalid_argument("Неизвестный параметр: " + unknown);
    }
  }
  return conf;
}

std::ostream &operator<<(std::ostream &os, const Config &conf) {
  os << "Конфигурация: \n"
     << "\tАдрес: " << conf.get_address() << "\n"
     << "\tПорт: " << conf.get_port() << "\n"
     << "\tИндекс: " << conf.get_index() << "\n"
     << "\tРоль: " << conf.get_role() << "\n"
     << "\tБиблиотека: " << conf.get_lib() << "\n"
     << "\tФайл лога: "
     << (conf.get_log_file().empty() ? "<не задан>" : conf.get_log_file())
     << "\n";
  return os;
}

std::ostream &operator<<(std::ostream &os, const NetworkConfig &conf) {
  os << "NetworkConfig{address=" << conf.get_address()
     << ", port=" << conf.get_port() << ", role=" << conf.get_role() << "}";
  return os;
}

std::ostream &operator<<(std::ostream &os, const ApplicationData &data) {
  os << "Pseudo: " << data.get_pseudo() << '\n';
  os << "Type: " << data.get_type() << '\n';
  os << "Vector: ";
  data.print_vector(os);
  return os;
}

std::ostream &operator<<(std::ostream &os, VectorType type) {
  switch (type) {
  case VectorType::CHAR:
    return os << "CHAR";
  case VectorType::INT:
    return os << "INT";
  case VectorType::FLOAT:
    return os << "FLOAT";
  default:
    return os << "UNDEFINED";
  }
}

VectorType map_type(const std::string &type) {
  std::string upperType = to_upper(type);
  auto it = TYPE_MAP.find(upperType);
  if (it == TYPE_MAP.end()) {
    throw std::invalid_argument("Неизвестный тип вектора: " + type);
  }
  return it->second;
}
