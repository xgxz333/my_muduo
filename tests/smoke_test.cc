#include <assert.h>

#include "Timestamp.h"

int main() {
  my_muduo::Timestamp now = my_muduo::Timestamp::now();
  assert(!now.toString().empty());
  return 0;
}
