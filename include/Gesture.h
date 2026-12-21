#pragma once
#include <stdint.h>
#include <stdlib.h>

enum class Action { None, Tap, SwitchPhase, Display, More, Less };

class Gesture {
 public:
  void sample(uint32_t now, int x, int y, int rotation) {
    // Rotate CHSC6X coordinates into the display's coordinate system.
    for (int i = 0; i < rotation; ++i) {
      int oldX = x;
      x = y;
      y = 239 - oldX;
    }
    if (!active) {
      active = true;
      first = now;
      consumed = false;
      originX = x;
      originY = y;
      result = Action::Tap;
    }
    last = now;
    int dx = abs(x - originX), dy = y - originY;
    // Lock the first clear direction until release, even on a curved swipe.
    if (result != Action::Tap && result != Action::None) return;
    if (abs(dy) >= 35 && abs(dy) > dx) {
      result = dy < 0 ? Action::More : Action::Less;
    } else if (dx >= 35 && dx > abs(dy)) {
      result = Action::SwitchPhase;
    } else if (dx > 15 || abs(dy) > 15) {
      result = Action::None;
    }
  }

  Action release(uint32_t now) {
    if (!active) return Action::None;
    if (!consumed && result == Action::Tap && last - first >= 2000) {
      consumed = true;
      return Action::Display;
    }
    if (now - last < 120) return Action::None;
    active = false;
    if (consumed) return Action::None;
    if (result == Action::Tap && last - first >= 700) return Action::None;
    return result;
  }

 private:
  bool active = false;
  bool consumed = false;
  uint32_t first = 0, last = 0;
  int originX = 0, originY = 0;
  Action result = Action::None;
};
