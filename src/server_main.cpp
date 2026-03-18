#include "server.h"
#include <cstdlib>
#include <string>

LogLevel parseLevel(const std::string &s) {
  std::string lower = s;
  for (char &c : lower)
    c = tolower(c);
  if (lower == "debug")
    return LogLevel::DEBUG;
  if (lower == "info")
    return LogLevel::INFO;
  if (lower == "warn" || lower == "warning")
    return LogLevel::WARN;
  if (lower == "error")
    return LogLevel::ERROR;
  return LogLevel::INFO;
}

int main(int argc, char *argv[]) {
  short port = 1100;
  float scalar = 2.5f;
  std::string logFile = "server.log";
  std::string consoleLevelStr = "info";
  std::string fileLevelStr = "debug";

  // Разбор аргументов командной строки
  if (argc > 1)
    port = static_cast<short>(atoi(argv[1]));
  if (argc > 2)
    scalar = atof(argv[2]);
  if (argc > 3)
    logFile = argv[3];
  if (argc > 4)
    consoleLevelStr = argv[4];
  if (argc > 5)
    fileLevelStr = argv[5];

  LogLevel consoleLevel = parseLevel(consoleLevelStr);
  LogLevel fileLevel = parseLevel(fileLevelStr);

  auto handler =
      [scalar](const std::array<float, 4> &input) -> std::array<float, 4> {
    std::array<float, 4> output;
    for (int i = 0; i < 4; ++i) {
      output[i] = input[i] * scalar;
    }
    return output;
  };

  Server server(port, handler, consoleLevel, fileLevel, logFile);
  server.run();

  return 0;
}
