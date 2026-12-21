#include "Timer.h"
#include <cassert>
#include <initializer_list>

int main() {
  Timer timer;
  for (uint32_t t : {0u, UINT32_MAX - 1000u}) {
    timer.start(t);
    assert(timer.seconds(t) == 1200);
    timer.update(t + 1000, true);
    assert(timer.seconds(t + 1000) == 1199);
    auto end = t + Timer::interval;
    assert(timer.seconds(end - 1) == 1);
    timer.update(end, false);
    assert(timer.alarm() && timer.seconds(end) == 0 && timer.bright(end));
    assert(!timer.bright(end + 500));
    assert(timer.bright(end + 1000));
    timer.update(end + 1001, true);
    assert(!timer.alarm() && timer.seconds(end + 1001) == 1200);
  }
}
