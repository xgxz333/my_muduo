#include <functional>
#include <string.h>

#include "TcpServer.h"

#include "Logger.h"
#include "TcpConnection.h"

namespace my_muduo {

namespace {

EventLoop* CheckLoopNotNull(EventLoop* loop) {
	if (loop == nullptr) {
		LOG_FATAL("%s", "main loop is null");
	}
	return loop;
}

}  // namespace

TcpServer::TcpServer(EventLoop* loop,
										 const InetAddress& listenAddr,
										 const std::string& nameArg,
										 Option option)
		: loop_(CheckLoopNotNull(loop)),
			ipPort_(listenAddr.toIpPort()),
			name_(nameArg),
			acceptor_(new Acceptor(loop, listenAddr, option == kReusePort)),
			threadPool_(new EventLoopThreadPool(loop, name_)),
			started_(0),
			nextConnId_(1),
			numThreads_(0) {
	acceptor_->setNewConnectionCallback(
			std::bind(&TcpServer::newConnection, this, std::placeholders::_1, std::placeholders::_2));
}

TcpServer::~TcpServer() {
	for (auto& item : connections_) {
		TcpConnectionPtr conn(item.second);
		item.second.reset();
		conn->getLoop()->runInLoop(
				std::bind(&TcpConnection::connectDestroyed, conn));
	}
}

void TcpServer::setThreadNum(int numThreads) {
	numThreads_ = numThreads;
	threadPool_->setThreadNum(numThreads);
}

void TcpServer::start() {
	if (started_.fetch_add(1) == 0) {
		threadPool_->start(threadInitCallback_);
		loop_->runInLoop(std::bind(&Acceptor::listen, acceptor_.get()));
	}
}

void TcpServer::newConnection(int sockfd, const InetAddress& peerAddr) {
	EventLoop* ioLoop = threadPool_->getNextLoop();

	char buf[64] = {0};
	snprintf(buf, sizeof(buf), "-%s#%d", ipPort_.c_str(), nextConnId_);
	++nextConnId_;
	const std::string connName = name_ + buf;

	struct sockaddr_in local;
	::memset(&local, 0, sizeof(local));
	socklen_t addrlen = static_cast<socklen_t>(sizeof(local));
	if (::getsockname(sockfd, reinterpret_cast<struct sockaddr*>(&local), &addrlen) < 0) {
		LOG_ERROR("TcpServer::newConnection getsockname failed, errno=%d", errno);
	}
	InetAddress localAddr(local);

	TcpConnectionPtr conn(new TcpConnection(
			ioLoop, connName, sockfd, localAddr, peerAddr));

	connections_[connName] = conn;
	conn->setConnectionCallback(connectionCallback_);
	conn->setMessageCallback(messageCallback_);
	conn->setWriteCompleteCallback(writeCompleteCallback_);
	conn->setCloseCallback(
			std::bind(&TcpServer::removeConnection, this, std::placeholders::_1));

	ioLoop->runInLoop(std::bind(&TcpConnection::connectEstablished, conn));
}

void TcpServer::removeConnection(const TcpConnectionPtr& conn) {
	loop_->runInLoop(
			std::bind(&TcpServer::removeConnectionInLoop, this, conn));
}

void TcpServer::removeConnectionInLoop(const TcpConnectionPtr& conn) {
	connections_.erase(conn->name());
	EventLoop* ioLoop = conn->getLoop();
	ioLoop->queueInLoop(std::bind(&TcpConnection::connectDestroyed, conn));
}

}  // namespace my_muduo
