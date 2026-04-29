#include <stdlib.h>

#include "Poller.h"
#include "EPollPoller.h"

namespace my_muduo {

Poller* Poller::newDefaultPoller(EventLoop* loop) {
  if (::getenv("MUDUO_USE_POLL")) {
    return nullptr;
  }

  return new EPollPoller(loop);
}

}  // namespace my_muduo
