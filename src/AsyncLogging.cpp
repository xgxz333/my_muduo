#include "AsyncLogging.h"

#include <chrono>

namespace my_muduo {

AsyncLogging::AsyncLogging(const std::string& basename, int flushInterval)
    : flushInterval_(flushInterval),
      running_(false),
      basename_(basename),
      currentBuffer_(new Buffer),
      nextBuffer_(new Buffer) {
  currentBuffer_->reset();
  nextBuffer_->reset();
  buffers_.reserve(16);
}

AsyncLogging::~AsyncLogging() {
  if (running_.load()) {
    stop();
  }
}

void AsyncLogging::append(const char* logline, int len) {
  std::lock_guard<std::mutex> lock(mutex_);

  if (currentBuffer_->avail() >= len) {
    currentBuffer_->append(logline, len);
  } else {
    buffers_.push_back(std::move(currentBuffer_));

    if (nextBuffer_) {
      currentBuffer_ = std::move(nextBuffer_);
    } else {
      currentBuffer_.reset(new Buffer);
    }

    currentBuffer_->reset();
    currentBuffer_->append(logline, len);
    cond_.notify_one();
  }
}

void AsyncLogging::start() {
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true)) {
    return;
  }
  thread_ = std::thread(&AsyncLogging::threadFunc, this);
}

void AsyncLogging::stop() {
  bool expected = true;
  if (!running_.compare_exchange_strong(expected, false)) {
    return;
  }
  cond_.notify_one();
  if (thread_.joinable()) {
    thread_.join();
  }
}

void AsyncLogging::threadFunc() {
  BufferPtr newBuffer1(new Buffer);
  BufferPtr newBuffer2(new Buffer);
  newBuffer1->reset();
  newBuffer2->reset();
  BufferVector buffersToWrite;
  buffersToWrite.reserve(16);

  LogFile output(basename_, 10 * 1024 * 1024);

  while (running_.load()) {
    {
      std::unique_lock<std::mutex> lock(mutex_);
      if (buffers_.empty()) {
        cond_.wait_for(lock, std::chrono::seconds(flushInterval_));
      }

      buffers_.push_back(std::move(currentBuffer_));
      currentBuffer_ = std::move(newBuffer1);
      buffersToWrite.swap(buffers_);

      if (!nextBuffer_) {
        nextBuffer_ = std::move(newBuffer2);
      }
    }

    for (const auto& buffer : buffersToWrite) {
      output.append(buffer->data(), static_cast<size_t>(buffer->length()));
    }
    output.flush();

    if (buffersToWrite.size() > 2) {
      buffersToWrite.resize(2);
    }

    if (!newBuffer1 && !buffersToWrite.empty()) {
      newBuffer1 = std::move(buffersToWrite.back());
      buffersToWrite.pop_back();
      newBuffer1->reset();
    }

    if (!newBuffer2 && !buffersToWrite.empty()) {
      newBuffer2 = std::move(buffersToWrite.back());
      buffersToWrite.pop_back();
      newBuffer2->reset();
    }

    buffersToWrite.clear();
  }

  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (currentBuffer_ && currentBuffer_->length() > 0) {
      buffers_.push_back(std::move(currentBuffer_));
    }
    buffersToWrite.swap(buffers_);
  }

  for (const auto& buffer : buffersToWrite) {
    output.append(buffer->data(), static_cast<size_t>(buffer->length()));
  }
  output.flush();
}

}  // namespace my_muduo
