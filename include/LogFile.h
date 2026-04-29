#pragma once

#include <stdio.h>

#include <memory>
#include <string>

namespace my_muduo {

class LogFile {
 public:
  explicit LogFile(const std::string& basename, size_t rollSize = 10 * 1024 * 1024);
  ~LogFile();

  void append(const char* logline, size_t len);
  void flush();

 private:
  std::string getLogFileName(const std::string& basename) const;

  const std::string basename_;
  const size_t rollSize_;
  size_t writtenBytes_;
  FILE* fp_;
};

}  // namespace my_muduo
