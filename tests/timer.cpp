#include "Timer.h"
#include "Gesture.h"
#include <cassert>
#include <initializer_list>

int main() {
  Timer tapped;
  tapped.restore(25);
  tapped.start(0, 5000);
  tapped.tap(1000);
  assert(tapped.paused() && !tapped.standing());
  tapped.tap(2000);
  assert(!tapped.paused() && !tapped.standing());
  tapped.update(6000, false);
  assert(tapped.alarm());
  tapped.tap(6100);
  assert(tapped.standing() && !tapped.paused() && !tapped.alarm());
  assert(tapped.seconds(6100) == 1500);
  Gesture gesture;
  for (int delta : {-100, 100, 4, 25}) {
    gesture.sample(0, 120, 120, 3);
    gesture.sample(40, 120 + delta, 122, 3);
    assert(gesture.release(100) == Action::None);
    Action expected = delta == -100 ? Action::More : delta == 100 ? Action::Less :
                      delta == 4 ? Action::Tap : Action::None;
    assert(gesture.release(160) == expected);
    assert(gesture.release(200) == Action::None);
  }
  for (int delta : {-80, 80}) {
    gesture.sample(500, 120, 120, 3);
    gesture.sample(540, 130, 120 + delta, 3);
    gesture.sample(580, 210, 120 + delta, 3);
    assert(gesture.release(700) == Action::SwitchPhase);
    assert(gesture.release(820) == Action::None);
  }
  for (int i = 0; i <= 1500; i += 50) {
    gesture.sample(i, 100, 100, 3);
    assert(gesture.release(i) == Action::None);
  }
  assert(gesture.release(1700) == Action::None);
  for (int i = 0; i <= 4500; i += 50) {
    gesture.sample(i, 100, 100, 3);
    assert(gesture.release(i) == (i == 2000 ? Action::Display : Action::None));
  }
  assert(gesture.release(4700) == Action::None);
  Timer sleepTest;
  sleepTest.start(0);
  sleepTest.toggleDisplay(10000);
  sleepTest.update(2000000, false);
  assert(sleepTest.asleep() && sleepTest.seconds(2000000) == 1190);
  sleepTest.toggleDisplay(2000000);
  assert(!sleepTest.asleep() && sleepTest.seconds(2001000) == 1189);
  sleepTest.togglePause(2001000);
  sleepTest.toggleDisplay(2002000);
  sleepTest.toggleDisplay(2003000);
  assert(sleepTest.paused() && sleepTest.seconds(2004000) == 1189);
  Timer restored;
  restored.restore(23);
  assert(restored.minutes() == 20);
  restored.restore(25);
  restored.start(0);
  restored.togglePause(150000);
  restored.update(2000000, false);
  assert(restored.paused() && restored.seconds(2000000) == 1350);
  restored.adjust(2000000, false);
  assert(restored.seconds(2000000) == 1050 && restored.minutes() == 20);
  restored.togglePause(2000000);
  assert(restored.seconds(2001000) == 1049);
  restored.togglePause(2001000);
  restored.update(2002000, true);
  assert(!restored.paused() && restored.seconds(2002000) == 1200);
  Timer adjusted;
  adjusted.start(0);
  adjusted.adjust(10000, true);
  assert(adjusted.seconds(10000) == 1490 && !adjusted.standing());
  adjusted.adjust(11000, false);
  assert(adjusted.seconds(11000) == 1189);
  for (int i = 0; i < 4; ++i) adjusted.adjust(12000, false);
  assert(adjusted.minutes() == 5 && adjusted.seconds(12000) == 288);
  for (int i = 0; i < 25; ++i) adjusted.adjust(13000, true);
  assert(adjusted.totalSeconds() == 95 * 60);
  adjusted.update(14000, true);
  assert(adjusted.standing() && adjusted.seconds(14000) == 5700);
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
