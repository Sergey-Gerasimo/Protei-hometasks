#include "app.h"
#include "config.h"
#include <getopt.h>

// Программа принимает следующие параметры при запуске:
// - IP-адрес (указывается после фалага -a. Например -a 127.0.1.0)
// - Порт (указывается после флага -p. Например -p 8000)
// - Роль (указывается после флага -r. Например -r client)
// - Индекс (указывается после флага -i. Например -i 0)
// - Билиблиотека (указывается после флага -L. Например -L MyLib)

int main(int argc, char *argv[]) {
  Config conf = load_from_params(argc, argv);
  Application app = Application(conf);

  return app.run();
}
