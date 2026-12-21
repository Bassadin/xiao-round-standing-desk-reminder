#include "Timer.h"
#include <cassert>
#include <initializer_list>

int main() {
  for (uint32_t t : {0u, UINT32_MAX - 1000u}) {
    Timer timer;
    timer.start(t);
    assert(!timer.standing());
    assert(timer.seconds(t) == 1200);
    timer.update(t + 1000, true);
    assert(timer.standing() && timer.seconds(t + 1000) == 1200);
    t += 1000;
    timer.update(t + 1000, false);
    assert(timer.standing() && timer.seconds(t + 1000) == 1199);
    auto end = t + Timer::interval;
    assert(timer.seconds(end - 1) == 1);
    timer.update(end, false);
    assert(timer.alarm() && timer.seconds(end) == 0 && timer.bright(end));
    assert(!timer.bright(end + 500));
    assert(timer.bright(end + 1000));
    timer.update(end + 1000, false);
    assert(timer.alarm() && timer.standing());
    timer.update(end + 1001, true);
    assert(!timer.standing());
    assert(!timer.alarm() && timer.seconds(end + 1001) == 1200);
  }
}
