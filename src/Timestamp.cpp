#include "Timestamp.h"

#include <stdio.h>
#include <time.h>

namespace my_muduo {

Timestamp::Timestamp() : microSecondsSinceEpoch_(0) {}

Timestamp::Timestamp(int64_t microSecondsSinceEpoch)
    : microSecondsSinceEpoch_(microSecondsSinceEpoch) {}

Timestamp Timestamp::now() {
  const time_t now_seconds = time(NULL);
  return Timestamp(static_cast<int64_t>(now_seconds));
}

std::string Timestamp::toString() const {
  char buf[64] = {0};
  const time_t seconds = static_cast<time_t>(microSecondsSinceEpoch_);
  const struct tm* local_tm = localtime(&seconds);
  if (local_tm == NULL) {
    return "";
  }

  snprintf(buf,
           sizeof(buf),
           "%04d/%02d/%02d %02d:%02d:%02d",
           local_tm->tm_year + 1900,
           local_tm->tm_mon + 1,
           local_tm->tm_mday,
           local_tm->tm_hour,
           local_tm->tm_min,
           local_tm->tm_sec);
  return buf;
}

}  // namespace my_muduo
