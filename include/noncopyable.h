#ifndef MY_MUDUO_NONCOPYABLE_H
#define MY_MUDUO_NONCOPYABLE_H

namespace my_muduo {

class noncopyable {
 protected:
  noncopyable() {}
  ~noncopyable() {}

 private:
  noncopyable(const noncopyable&);
  noncopyable& operator=(const noncopyable&);
};

}  // namespace my_muduo

#endif  // MY_MUDUO_NONCOPYABLE_H
