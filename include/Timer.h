#pragma once
#include <stdint.h>

class Timer {
 public:
  static constexpr uint32_t interval = 20 * 60 * 1000;
  void start(uint32_t now, uint32_t duration = interval) {
    started = now;
    length = duration;
    expired = false;
  }
  void update(uint32_t now, bool pressedEdge) {
    if (pressedEdge) {
      upright = !upright;
      start(now);
    }
    if (now - started >= length) expired = true;
  }
  uint32_t seconds(uint32_t now) const {
    const uint32_t elapsed = now - started;
    return expired || elapsed >= length ? 0 : (length - elapsed + 999) / 1000;
  }
  bool alarm() const { return expired; }
  uint32_t totalSeconds() const { return (length + 999) / 1000; }
  void adjust(uint32_t now, bool more) {
    constexpr uint32_t step = 5 * 60 * 1000;
    constexpr uint32_t limit = 95 * 60 * 1000;
    if (expired) {
      if (more) start(now, step);
      return;
    }
    if (more) {
      if (length <= limit - step) length += step;
    } else if (now - started + step >= length) {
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
  uint32_t started = 0, length = interval;
  bool expired = false;
};
