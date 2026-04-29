#include <cstdarg>

#include "Logger.h"
#include "Timestamp.h"

namespace my_muduo {

Logger::Logger() : logLevel_(INFO), asyncLogging_("my_muduo", 3) {
  asyncLogging_.start();
}

Logger::~Logger() { asyncLogging_.stop(); }

Logger& Logger::instance() {
  static Logger logger;
  return logger;
}

void Logger::setLogLevel(int level) { logLevel_.store(level); }

const char* Logger::levelToPrefix(int level) const {
  switch (level) {
    case INFO:
      return "[INFO]";
    case ERROR:
      return "[ERROR]";
    case FATAL:
      return "[FATAL]";
    case DEBUG:
      return "[DEBUG]";
    default:
      return "[INFO]";
  }
}

void Logger::log(const std::string& msg) { log(logLevel_.load(), msg); }

void Logger::log(int level, const std::string& msg) {
  std::string line;
  line.reserve(msg.size() + 64);
  line.append(levelToPrefix(level));
  line.append(Timestamp::now().toString());
  line.append(" : ");
  line.append(msg);
  line.push_back('\n');

  asyncLogging_.append(line.c_str(), static_cast<int>(line.size()));
}

void Logger::logFormat(int level, const char* fmt, ...) {
  char buf[1024] = {0};
  va_list args;
  va_start(args, fmt);
  ::vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  log(level, buf);
}

}  // namespace my_muduo
