#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "noncopyable.h"
#include "Timestamp.h"
#include "CurrentThread.h"

namespace my_muduo {

class Channel;
class Poller;

class EventLoop : noncopyable {
 public:
  using Functor = std::function<void()>;

  EventLoop();
  ~EventLoop();

  void loop();
  void quit();

  Timestamp pollReturnTime() const { return pollRetureTime_; }

  void runInLoop(Functor cb);
  void queueInLoop(Functor cb);

  void wakeup();

  void updateChannel(Channel *channel);
  void removeChannel(Channel *channel);
  bool hasChannel(Channel *channel);

  bool isInLoopThread() const { return threadId_ == CurrentThread::tid(); }

 private:
  using ChannelList = std::vector<Channel *>;

  void handleRead();
  void doPendingFunctors();

  std::atomic_bool looping_;
  std::atomic_bool quit_;
  std::atomic_bool callingPendingFunctors_;

  const pid_t threadId_;

  Timestamp pollRetureTime_;
  std::unique_ptr<Poller> poller_;

  int wakeupFd_;
  std::unique_ptr<Channel> wakeupChannel_;

  ChannelList activeChannels_;

  std::vector<Functor> pendingFunctors_;
  std::mutex mutex_;
};

}  // namespace my_muduo
