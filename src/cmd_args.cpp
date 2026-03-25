#include "cmd_args.h"
#include "config.h"
#include "server_config.h"
#include "utils.h"
#include <cstdlib>
#include <getopt.h>
#include <iostream>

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

static void printServerHelp(const char *progname) {
  std::cout
      << "Usage: " << progname << " [options]\n"
      << "Options:\n"
      << "  -a, --address <ip>        Server IP address (default: 127.0.0.1)\n"
      << "  -p, --port <port>         Port number (1-65535, default: 1100)\n"
      << "  -r, --role <role>         User role (admin/moderator/user, "
         "default: user)\n"
      << "  -s, --scalar <value>      Scalar multiplier (default: 2.5)\n"
      << "  -l, --log-file <file>     Log file path (default: server.log)\n"
      << "  -c, --console-level <level> Console log level "
         "(debug/info/warn/error, default: info)\n"
      << "  -f, --file-level <level>   File log level (debug/info/warn/error, "
         "default: debug)\n"
      << "  -h, --help                Show this help message\n";
}

ServerConfig load_server_config(int argc, char **argv) {
  ServerConfig cfg;

  // Проверка помощи
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      printServerHelp(argv[0]);
      exit(EXIT_SUCCESS);
    }
  }

  static struct option long_options[] = {
      {"address", required_argument, 0, 'a'},
      {"port", required_argument, 0, 'p'},
      {"role", required_argument, 0, 'r'},
      {"scalar", required_argument, 0, 's'},
      {"log-file", required_argument, 0, 'l'},
      {"console-level", required_argument, 0, 'c'},
      {"file-level", required_argument, 0, 'f'},
      {"help", no_argument, 0, 'h'},
      {0, 0, 0, 0}};

  int c;
  while ((c = getopt_long(argc, argv, "a:p:r:s:l:c:f:h", long_options,
                          nullptr)) != -1) {
    switch (c) {
    case 'a':
      cfg.set_address(optarg);
      break;
    case 'p': {
      char *end;
      long val = strtol(optarg, &end, 10);
      if (*end != '\0' || val <= 0 || val > 65535) {
        std::cerr << "Ошибка: порт должен быть числом от 1 до 65535\n";
        exit(EXIT_FAILURE);
      }
      cfg.set_port(static_cast<int>(val));
      break;
    }
    case 'r':
      cfg.set_role(map_role(optarg));
      break;
    case 's': {
      char *end;
      float val = strtof(optarg, &end);
      if (*end != '\0') {
        std::cerr << "Ошибка: скаляр должен быть числом\n";
        exit(EXIT_FAILURE);
      }
      cfg.set_scalar(val);
      break;
    }
    case 'l':
      cfg.set_log_file(optarg);
      break;
    case 'c':
      cfg.set_console_level(parseLevel(optarg));
      break;
    case 'f':
      cfg.set_file_level(parseLevel(optarg));
      break;
    case 'h':
      printServerHelp(argv[0]);
      exit(EXIT_SUCCESS);
    default:
      printServerHelp(argv[0]);
      exit(EXIT_FAILURE);
    }
  }

  if (optind < argc) {
    char *end;
    long val = strtol(argv[optind], &end, 10);
    if (*end == '\0' && val > 0 && val <= 65535) {
      cfg.set_port(static_cast<int>(val));
    } else {
      std::cerr << "Ошибка: неверный порт в позиционном аргументе\n";
      exit(EXIT_FAILURE);
    }
    optind++;
  }
  if (optind < argc) {
    char *end;
    float val = strtof(argv[optind], &end);
    if (*end == '\0') {
      cfg.set_scalar(val);
    } else {
      std::cerr << "Ошибка: неверный скаляр в позиционном аргументе\n";
      exit(EXIT_FAILURE);
    }
  }

  return cfg;
}
