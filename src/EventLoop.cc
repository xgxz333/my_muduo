#include "EventLoop.h"

#include <sys/eventfd.h>

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

#include "Channel.h"
#include "Logger.h"
#include "Poller.h"

namespace my_muduo {

__thread EventLoop* t_loopInThisThread = nullptr;

const int kPollTimeMs = 10000;

namespace {

int createEventfd() {
	int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
	if (evtfd < 0) {
		LOG_FATAL("eventfd failed errno=%d", errno);
	}
	return evtfd;
}

}  // namespace

EventLoop::EventLoop()
		: looping_(false),
			quit_(false),
			callingPendingFunctors_(false),
			threadId_(CurrentThread::tid()),
			poller_(Poller::newDefaultPoller(this)),
			wakeupFd_(createEventfd()),
			wakeupChannel_(new Channel(this, wakeupFd_)) {
	if (t_loopInThisThread) {
		LOG_FATAL("Another EventLoop exists in this thread %d", threadId_);
	}
	t_loopInThisThread = this;

	wakeupChannel_->setReadCallback([this](Timestamp) { handleRead(); });
	wakeupChannel_->enableReading();
}

EventLoop::~EventLoop() {
	wakeupChannel_->disableAll();
	wakeupChannel_->remove();
	::close(wakeupFd_);
	t_loopInThisThread = nullptr;
}

void EventLoop::loop() {
	looping_ = true;
	quit_ = false;

	while (!quit_) {
		activeChannels_.clear();
		pollRetureTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
		for (Channel* channel : activeChannels_) {
			channel->handleEvent(pollRetureTime_);
		}
		doPendingFunctors();
	}

	looping_ = false;
}

void EventLoop::quit() {
	quit_ = true;
	if (!isInLoopThread()) {
		wakeup();
	}
}

void EventLoop::runInLoop(Functor cb) {
	if (isInLoopThread()) {
		cb();
	} else {
		queueInLoop(std::move(cb));
	}
}

void EventLoop::queueInLoop(Functor cb) {
	{
		std::lock_guard<std::mutex> lock(mutex_);
		pendingFunctors_.push_back(std::move(cb));
	}

	if (!isInLoopThread() || callingPendingFunctors_) {
		wakeup();
	}
}

void EventLoop::wakeup() {
	uint64_t one = 1;
	ssize_t n = ::write(wakeupFd_, &one, sizeof(one));
	if (n != static_cast<ssize_t>(sizeof(one))) {
		LOG_ERROR("EventLoop::wakeup writes %zd bytes instead of 8", n);
	}
}

void EventLoop::updateChannel(Channel* channel) { poller_->updateChannel(channel); }

void EventLoop::removeChannel(Channel* channel) { poller_->removeChannel(channel); }

bool EventLoop::hasChannel(Channel* channel) { return poller_->hasChannel(channel); }

void EventLoop::handleRead() {
	uint64_t one = 1;
	ssize_t n = ::read(wakeupFd_, &one, sizeof(one));
	if (n != static_cast<ssize_t>(sizeof(one))) {
		LOG_ERROR("EventLoop::handleRead reads %zd bytes instead of 8", n);
	}
}

void EventLoop::doPendingFunctors() {
	std::vector<Functor> functors;
	callingPendingFunctors_ = true;

	{
		std::lock_guard<std::mutex> lock(mutex_);
		functors.swap(pendingFunctors_);
	}

	for (const Functor& functor : functors) {
		functor();
	}

	callingPendingFunctors_ = false;
}

}  // namespace my_muduo
