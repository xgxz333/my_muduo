#include "Buffer.h"

#include <errno.h>
#include <sys/uio.h>
#include <unistd.h>

namespace my_muduo {

ssize_t Buffer::readFd(int fd, int* saveErrno) {
  char extrabuf[65536];
  struct iovec vec[2];

  const size_t writable = writableBytes();
  vec[0].iov_base = beginWrite();
  vec[0].iov_len = writable;
  vec[1].iov_base = extrabuf;
  vec[1].iov_len = sizeof(extrabuf);

  const int iovcnt = (writable >= sizeof(extrabuf)) ? 1 : 2;
  const ssize_t n = ::readv(fd, vec, iovcnt);

  if (n < 0) {
    *saveErrno = errno;
  } else if (static_cast<size_t>(n) <= writable) {
    writerIndex_ += static_cast<size_t>(n);
  } else {
    writerIndex_ = buffer_.size();
    append(extrabuf, static_cast<size_t>(n) - writable);
  }

  return n;
}

ssize_t Buffer::writeFd(int fd, int* saveErrno) {
  const ssize_t n = ::write(fd, peek(), readableBytes());
  if (n < 0) {
    *saveErrno = errno;
  }
  return n;
}

}  // namespace my_muduo
