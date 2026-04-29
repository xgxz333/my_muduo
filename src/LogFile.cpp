#include "LogFile.h"

#include <time.h>

namespace my_muduo {

LogFile::LogFile(const std::string& basename, size_t rollSize)
    : basename_(basename), rollSize_(rollSize), writtenBytes_(0), fp_(nullptr) {
  fp_ = ::fopen(getLogFileName(basename_).c_str(), "ae");
  if (fp_) {
    ::setvbuf(fp_, nullptr, _IOFBF, 64 * 1024);
  }
}

LogFile::~LogFile() {
  if (fp_) {
    ::fflush(fp_);
    ::fclose(fp_);
  }
}

void LogFile::append(const char* logline, size_t len) {
  if (!fp_ || len == 0) {
    return;
  }

  size_t n = ::fwrite(logline, 1, len, fp_);
  writtenBytes_ += n;

  if (n < len) {
    size_t remain = len - n;
    while (remain > 0) {
      size_t x = ::fwrite(logline + n, 1, remain, fp_);
      if (x == 0) {
        break;
      }
      n += x;
      remain = len - n;
      writtenBytes_ += x;
    }
  }

  if (writtenBytes_ >= rollSize_) {
    ::fflush(fp_);
    ::fclose(fp_);
    fp_ = ::fopen(getLogFileName(basename_).c_str(), "ae");
    if (fp_) {
      ::setvbuf(fp_, nullptr, _IOFBF, 64 * 1024);
      writtenBytes_ = 0;
    }
  }
}

void LogFile::flush() {
  if (fp_) {
    ::fflush(fp_);
  }
}

std::string LogFile::getLogFileName(const std::string& basename) const {
  char timebuf[64] = {0};
  time_t now = ::time(nullptr);
  struct tm tm_time;
  localtime_r(&now, &tm_time);
  ::strftime(timebuf, sizeof(timebuf), "%Y%m%d-%H%M%S", &tm_time);

  std::string filename = basename;
  filename.push_back('.');
  filename.append(timebuf);
  filename.append(".log");
  return filename;
}

}  // namespace my_muduo
