#pragma once
#include <stdint.h>
#include <stdlib.h>

enum class Action { None, Tap, More, Less };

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
      originX = x;
      originY = y;
      result = Action::Tap;
    }
    last = now;
    int dx = abs(x - originX), dy = y - originY;
    if (result == Action::More || result == Action::Less) return;
    if (abs(dy) >= 35 && abs(dy) > dx) {
      result = dy < 0 ? Action::More : Action::Less;
    } else if (dx > 15 || abs(dy) > 15) {
      result = Action::None;
    }
  }

  Action release(uint32_t now) {
    if (!active || now - last < 120) return Action::None;
    active = false;
    return result;
  }

 private:
  bool active = false;
  uint32_t last = 0;
  int originX = 0, originY = 0;
  Action result = Action::None;
};
