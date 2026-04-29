#pragma once

#include <atomic>
#include <cstdarg>
#include <stdio.h>
#include <stdlib.h>

#include <string>

#include "AsyncLogging.h"
#include "noncopyable.h"

namespace my_muduo {

enum LogLevel {
	INFO,
	ERROR,
	FATAL,
	DEBUG,
};

class Logger : public noncopyable {
 public:
	static Logger& instance();
	~Logger();

	void setLogLevel(int level);

	void log(const std::string& msg);
	void log(int level, const std::string& msg);
	void logFormat(int level, const char* fmt, ...);

 private:
	Logger();
	const char* levelToPrefix(int level) const;

 private:
	std::atomic_int logLevel_;
	AsyncLogging asyncLogging_;
};

}  // namespace my_muduo

#define LOG_INFO(...)                                                          \
	do {                                                                        \
		my_muduo::Logger& logger = my_muduo::Logger::instance();                  \
		logger.logFormat(my_muduo::INFO, __VA_ARGS__);                            \
	} while (0)

#define LOG_ERROR(...)                                                         \
	do {                                                                        \
		my_muduo::Logger& logger = my_muduo::Logger::instance();                  \
		logger.logFormat(my_muduo::ERROR, __VA_ARGS__);                           \
	} while (0)

#define LOG_FATAL(...)                                                         \
	do {                                                                        \
		my_muduo::Logger& logger = my_muduo::Logger::instance();                  \
		logger.logFormat(my_muduo::FATAL, __VA_ARGS__);                           \
		exit(-1);                                                                  \
	} while (0)

#ifdef MUDEBUG
#define LOG_DEBUG(...)                                                         \
	do {                                                                        \
		my_muduo::Logger& logger = my_muduo::Logger::instance();                  \
		logger.logFormat(my_muduo::DEBUG, __VA_ARGS__);                           \
	} while (0)
#else
#define LOG_DEBUG(...)
#endif
