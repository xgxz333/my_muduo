#pragma once

#include <stdint.h>

#include <string>

namespace my_muduo {

class Timestamp {
 public:
  Timestamp();
  explicit Timestamp(int64_t microSecondsSinceEpoch);

  static Timestamp now();
  std::string toString() const;

 private:
  int64_t microSecondsSinceEpoch_;
};

}  // namespace my_muduo
