#pragma once
#include <stdint.h>

class Timer {
 public:
  static constexpr uint32_t interval = 20 * 60 * 1000;
  void restore(uint8_t minutes) {
    preset = minutes >= 5 && minutes <= 95 && minutes % 5 == 0
                 ? minutes * 60000u : interval;
  }
  uint8_t minutes() const { return preset / 60000u; }
  void start(uint32_t now) { start(now, preset); }
  void start(uint32_t now, uint32_t duration) {
    started = now;
    length = duration;
    expired = false;
    frozen = false;
  }
  bool paused() const { return frozen; }
  void tap(uint32_t now) {
    if (expired) update(now, true);
    else togglePause(now);
  }
  bool asleep() const { return displayOff; }
  void toggleDisplay(uint32_t now) {
    if (!displayOff) resumeOnWake = !expired && !frozen;
    if (resumeOnWake) togglePause(now);
    displayOff = !displayOff;
  }
  void togglePause(uint32_t now) {
    if (expired) return;
    if (frozen) started += now - pausedAt;
    else pausedAt = now;
    frozen = !frozen;
  }
  void update(uint32_t now, bool nextPhase) {
    if (nextPhase) {
      upright = !upright;
      start(now);
    }
    if (!frozen && now - started >= length) expired = true;
  }
  uint32_t seconds(uint32_t now) const {
    const uint32_t elapsed = (frozen ? pausedAt : now) - started;
    return expired || elapsed >= length ? 0 : (length - elapsed + 999) / 1000;
  }
  bool alarm() const { return expired; }
  uint32_t totalSeconds() const { return (length + 999) / 1000; }
  void adjust(uint32_t now, bool more) {
    constexpr uint32_t step = 5 * 60 * 1000;
    constexpr uint32_t limit = 95 * 60 * 1000;
    if (more && preset < limit) preset += step;
    else if (!more && preset > step) preset -= step;
    else return;
    if (expired) {
      if (more) start(now, step);
      return;
    }
    if (more) {
      if (length <= limit - step) length += step;
    } else if ((frozen ? pausedAt : now) - started + step >= length) {
      start(now, 0);
      expired = true;
    } else {
      length -= step;
    }
  }
  bool standing() const { return upright; }
  bool bright(uint32_t now) const {
    return expired && ((now - started - length) / 500) % 2 == 0;
  }
 private:
  bool upright = false;
  bool frozen = false;
  bool displayOff = false, resumeOnWake = false;
  uint32_t pausedAt = 0;
  uint32_t started = 0, length = interval, preset = interval;
  bool expired = false;
};
