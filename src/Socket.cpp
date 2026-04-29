#include "Socket.h"

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <string.h>

#include "Logger.h"
#include "InetAddress.h"

namespace my_muduo {

Socket::~Socket() {
  ::close(sockfd_);
}

void Socket::bindAddress(const InetAddress& localaddr) {
  if (::bind(sockfd_, reinterpret_cast<const struct sockaddr*>(localaddr.getSockAddr()), sizeof(struct sockaddr_in)) != 0) {
    LOG_FATAL("bindAddress error: %s", ::strerror(errno));
  }
}

void Socket::listen() {
  if (::listen(sockfd_, 1024) != 0) {
    LOG_FATAL("listen error: %s", ::strerror(errno));
  }
}

int Socket::accept(InetAddress* peeraddr) {
  struct sockaddr_in addr;
  socklen_t addrlen = sizeof(addr);
  int connfd = ::accept4(sockfd_, reinterpret_cast<struct sockaddr*>(&addr), &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);
  if (connfd >= 0 && peeraddr != nullptr) {
    peeraddr->setSockAddr(addr);
  }
  return connfd;
}

void Socket::shutdownWrite() {
  if (::shutdown(sockfd_, SHUT_WR) < 0) {
    LOG_ERROR("shutdownWrite error: %s", ::strerror(errno));
  }
}

void Socket::setTcpNoDelay(bool on) {
  int optval = on ? 1 : 0;
  ::setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, static_cast<socklen_t>(sizeof(optval)));
}

void Socket::setReuseAddr(bool on) {
  int optval = on ? 1 : 0;
  ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, static_cast<socklen_t>(sizeof(optval)));
}

void Socket::setReusePort(bool on) {
  int optval = on ? 1 : 0;
  ::setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, static_cast<socklen_t>(sizeof(optval)));
}

void Socket::setKeepAlive(bool on) {
  int optval = on ? 1 : 0;
  ::setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, static_cast<socklen_t>(sizeof(optval)));
}

}  // namespace my_muduo
