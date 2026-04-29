#include <errno.h>
#include <unistd.h>
#include <string.h>

#include "EPollPoller.h"

#include "Channel.h"
#include "Logger.h"

namespace my_muduo {

const int kNew = -1;
const int kAdded = 1;
const int kDeleted = 2;

EPollPoller::EPollPoller(EventLoop* loop)
    : Poller(loop),
      epollfd_(::epoll_create1(EPOLL_CLOEXEC)),
      events_(kInitEventListSize) {
  if (epollfd_ < 0) {
    LOG_FATAL("epoll_create1 error=%d", errno);
  }
}

EPollPoller::~EPollPoller() { ::close(epollfd_); }

Timestamp EPollPoller::poll(int timeoutMs, ChannelList* activeChannels) {
  LOG_DEBUG("EPollPoller::poll channels=%zu", channels_.size());

  const int numEvents = ::epoll_wait(
      epollfd_,
      &*events_.begin(),
      static_cast<int>(events_.size()),
      timeoutMs);
  const int savedErrno = errno;

  Timestamp now(Timestamp::now());
  if (numEvents > 0) {
    fillActiveChannels(numEvents, activeChannels);
    if (numEvents == static_cast<int>(events_.size())) {
      events_.resize(events_.size() * 2);
    }
  } else if (numEvents == 0) {
    // Timeout, no active events.
  } else {
    if (savedErrno != EINTR) {
      errno = savedErrno;
      LOG_ERROR("epoll_wait error=%d", savedErrno);
    }
  }

  return now;
}

void EPollPoller::updateChannel(Channel* channel) {
  const int index = channel->index();

  if (index == kNew || index == kDeleted) {
    if (index == kNew) {
      channels_[channel->fd()] = channel;
    }

    channel->set_index(kAdded);
    update(EPOLL_CTL_ADD, channel);
  } else {
    if (channel->isNoneEvent()) {
      update(EPOLL_CTL_DEL, channel);
      channel->set_index(kDeleted);
    } else {
      update(EPOLL_CTL_MOD, channel);
    }
  }
}

void EPollPoller::removeChannel(Channel* channel) {
  const int fd = channel->fd();
  const int index = channel->index();

  channels_.erase(fd);

  if (index == kAdded) {
    update(EPOLL_CTL_DEL, channel);
  }

  channel->set_index(kNew);
}

void EPollPoller::fillActiveChannels(int numEvents,
                                     ChannelList* activeChannels) const {
  for (int i = 0; i < numEvents; ++i) {
    Channel* channel = static_cast<Channel*>(events_[i].data.ptr);
    channel->set_revents(events_[i].events);
    activeChannels->push_back(channel);
  }
}

void EPollPoller::update(int operation, Channel* channel) {
  struct epoll_event event;
  ::memset(&event, 0, sizeof(event));

  const int fd = channel->fd();
  event.events = channel->events();
  event.data.ptr = channel;

  if (::epoll_ctl(epollfd_, operation, fd, &event) < 0) {
    if (operation == EPOLL_CTL_DEL) {
      LOG_ERROR("epoll_ctl del error=%d", errno);
    } else {
      LOG_FATAL("epoll_ctl add/mod error=%d", errno);
    }
  }
}

}  // namespace my_muduo
