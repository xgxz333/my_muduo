#pragma once

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string.h>
#include <string>
#include <thread>
#include <vector>

#include "LogFile.h"
#include "noncopyable.h"

namespace my_muduo {

template <int SIZE>
class FixedBuffer : public noncopyable {
 public:
  FixedBuffer() : cur_(0) {}

  int avail() const { return SIZE - cur_; }
  const char* data() const { return data_; }
  int length() const { return cur_; }

  void append(const char* buf, int len) {
    if (len <= avail()) {
      ::memcpy(data_ + cur_, buf, static_cast<size_t>(len));
      cur_ += len;
    }
  }

  void reset() { cur_ = 0; }

 private:
  char data_[SIZE];
  int cur_;
};

class AsyncLogging : public noncopyable {
 public:
  using Buffer = FixedBuffer<4000000>;
  using BufferPtr = std::unique_ptr<Buffer>;
  using BufferVector = std::vector<BufferPtr>;

  explicit AsyncLogging(const std::string& basename, int flushInterval = 3);
  ~AsyncLogging();

  void append(const char* logline, int len);
  void start();
  void stop();

 private:
  void threadFunc();

  const int flushInterval_;
  std::atomic_bool running_;
  const std::string basename_;

  std::thread thread_;
  std::mutex mutex_;
  std::condition_variable cond_;

  BufferPtr currentBuffer_;
  BufferPtr nextBuffer_;
  BufferVector buffers_;
};

}  // namespace my_muduo
