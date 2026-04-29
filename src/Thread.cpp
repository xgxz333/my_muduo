#include "Thread.h"

#include "CurrentThread.h"

#include <semaphore.h>
#include <stdio.h>

#include <utility>

namespace my_muduo {

std::atomic_int Thread::numCreated_(0);

Thread::Thread(ThreadFunc func, const std::string& name)
		: started_(false),
			joined_(false),
			thread_(),
			tid_(0),
			func_(std::move(func)),
			name_(name) {
	setDefaultName();
}

Thread::~Thread() {
	if (started_ && !joined_ && thread_ && thread_->joinable()) {
		thread_->detach();
	}
}

void Thread::start() {
	started_ = true;

	sem_t sem;
	sem_init(&sem, 0, 0);

	thread_.reset(new std::thread([this, &sem]() {
		tid_ = CurrentThread::tid();
		sem_post(&sem);
		func_();
	}));

	sem_wait(&sem);
	sem_destroy(&sem);
}

void Thread::join() {
	joined_ = true;
	thread_->join();
}

void Thread::setDefaultName() {
	const int num = ++numCreated_;
	if (name_.empty()) {
		char buf[32] = {0};
		snprintf(buf, sizeof(buf), "Thread%d", num);
		name_ = buf;
	}
}

}  // namespace my_muduo
