#include "logger.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

LogLevel Logger::consoleLevel_ = LogLevel::INFO;
LogLevel Logger::fileLevel_ = LogLevel::DEBUG;
std::ofstream Logger::fileStream_;
std::mutex Logger::mutex_;

void Logger::setConsoleLevel(LogLevel level) { consoleLevel_ = level; }

void Logger::setFileLevel(LogLevel level) { fileLevel_ = level; }

void Logger::setLogFile(const std::string &filename) {
  if (fileStream_.is_open()) {
    fileStream_.close();
  }
  if (!filename.empty()) {
    fileStream_.open(filename, std::ios::app);
  }
}

void Logger::shutdown() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (fileStream_.is_open()) {
    fileStream_.close();
  }
}

void Logger::init(LogLevel consoleLevel, LogLevel fileLevel,
                  const std::string &filename) {
  setConsoleLevel(consoleLevel);
  setFileLevel(fileLevel);
  setLogFile(filename);
}

void Logger::debug(const std::string &msg) { log(LogLevel::DEBUG, msg); }
void Logger::info(const std::string &msg) { log(LogLevel::INFO, msg); }
void Logger::warn(const std::string &msg) { log(LogLevel::WARN, msg); }
void Logger::error(const std::string &msg) { log(LogLevel::ERROR, msg); }

void Logger::log(LogLevel level, const std::string &msg) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::string timestamp = currentTimestamp();
  std::string levelStr = levelToString(level);
  std::string fullMsg = "[" + timestamp + "] [" + levelStr + "] " + msg;

  if (consoleLevel_ != LogLevel::NONE &&
      static_cast<int>(level) >= static_cast<int>(consoleLevel_)) {
    std::cout << fullMsg << std::endl;
  }

  if (fileLevel_ != LogLevel::NONE &&
      static_cast<int>(level) >= static_cast<int>(fileLevel_) &&
      fileStream_.is_open()) {
    fileStream_ << fullMsg << std::endl;
    fileStream_.flush();
  }
}

std::string Logger::levelToString(LogLevel level) {
  switch (level) {
  case LogLevel::DEBUG:
    return "DEBUG";
  case LogLevel::INFO:
    return "INFO";
  case LogLevel::WARN:
    return "WARN";
  case LogLevel::ERROR:
    return "ERROR";
  case LogLevel::NONE:
    return "NONE";
  default:
    return "UNKNOWN";
  }
}

std::string Logger::currentTimestamp() {
  auto now = std::chrono::system_clock::now();
  auto in_time_t = std::chrono::system_clock::to_time_t(now);
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) %
            1000;

  std::stringstream ss;
  ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
  ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
  return ss.str();
}
