#include <stdio.h>

#include <memory>

#include "EventLoopThreadPool.h"
#include "EventLoopThread.h"
#include "Logger.h"

namespace my_muduo {

EventLoopThreadPool::EventLoopThreadPool(EventLoop* baseLoop, const std::string& nameArg)
    : baseLoop_(baseLoop),
      name_(nameArg),
      started_(false),
      numThreads_(0),
      next_(0) {}

EventLoopThreadPool::~EventLoopThreadPool() {
  // Don't delete loop, it's stack variable.
}

void EventLoopThreadPool::start(const ThreadInitCallback& cb) {
  started_ = true;

  for (int i = 0; i < numThreads_; ++i) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s%d", name_.c_str(), i);

    std::unique_ptr<EventLoopThread> thread(new EventLoopThread(cb, buf));
    EventLoop* loop = thread->startLoop();
    threads_.push_back(std::move(thread));
    loops_.push_back(loop);
  }

  if (numThreads_ == 0 && cb) {
    cb(baseLoop_);
  }
}

EventLoop* EventLoopThreadPool::getNextLoop() {
  EventLoop* loop = baseLoop_;
  if (!loops_.empty()) {
    loop = loops_[next_];
    ++next_;
    if (next_ >= static_cast<int>(loops_.size())) {
      next_ = 0;
    }
  }
  return loop;
}

std::vector<EventLoop*> EventLoopThreadPool::getAllLoops() {
  if (loops_.empty()) {
    return std::vector<EventLoop*>(1, baseLoop_);
  }
  return loops_;
}

}  // namespace my_muduo
