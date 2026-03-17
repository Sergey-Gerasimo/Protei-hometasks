#ifndef LOGGER_H
#define LOGGER_H

#include <fstream>
#include <mutex>
#include <string>

enum class LogLevel { DEBUG, INFO, WARN, ERROR, NONE };

class Logger {
public:
  static void setConsoleLevel(LogLevel level);
  static void setFileLevel(LogLevel level);
  static void setLogFile(const std::string &filename);
  static void shutdown();

  static void init(LogLevel consoleLevel = LogLevel::INFO,
                   LogLevel fileLevel = LogLevel::DEBUG,
                   const std::string &filename = "");

  static void debug(const std::string &msg);
  static void info(const std::string &msg);
  static void warn(const std::string &msg);
  static void error(const std::string &msg);

private:
  static LogLevel consoleLevel_;
  static LogLevel fileLevel_;
  static std::ofstream fileStream_;
  static std::mutex mutex_;

  static void log(LogLevel level, const std::string &msg);
  static std::string levelToString(LogLevel level);
  static std::string currentTimestamp();
};

#endif
