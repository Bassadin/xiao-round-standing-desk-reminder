#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GC9A01A.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include "Timer.h"

constexpr uint8_t touchAddress = 0x2e, bootPin = 9;
constexpr uint8_t runningBrightness = 128; // 50% PWM
constexpr uint16_t green = 0x47ac, blue = 0x453f, coral = 0xfa64, white = 0xffff, dark = 0x0863;
Adafruit_GC9A01A lcd(D1, D3, -1);
GFXcanvas16 frame(240, 240);
Timer timer;
unsigned touchPackets = 0;

void label(const char* text, int y, const GFXfont* font, uint16_t color) {
  int16_t x0, y0;
  uint16_t w, h;
  frame.setFont(font);
  frame.setTextColor(color);
  frame.getTextBounds(text, 0, 0, &x0, &y0, &w, &h);
  frame.setCursor(120 - w / 2 - x0, y - h / 2 - y0);
  frame.print(text);
}

void postureIcon(bool standing, uint16_t color) {
  const int x = standing ? 120 : 115;
  frame.fillCircle(x, 30, 4, color);
  frame.fillRoundRect(x - 2, 36, 5, 11, 2, color);
  if (standing) {
    frame.fillRoundRect(112, 36, 17, 3, 1, color);
    for (int dx : {-8, 6}) frame.fillRoundRect(x + dx, 37, 3, 9, 1, color);
    for (int dx : {-4, 2}) frame.fillRoundRect(x + dx, 45, 3, 11, 1, color);
  } else {
    frame.fillRoundRect(108, 36, 3, 20, 1, color);
    frame.fillRect(110, 49, 13, 2, color);
    frame.fillRect(115, 44, 14, 3, color);
    frame.fillRoundRect(126, 44, 3, 12, 1, color);
    frame.fillRoundRect(115, 38, 11, 3, 1, color);
  }
}

void render(unsigned seconds, bool flash) {
  const bool alarm = timer.alarm();
  const bool standing = timer.standing();
  const uint16_t accent = flash ? white : (standing ? green : blue);
  frame.fillScreen(flash ? coral : dark);
  frame.fillCircle(120, 120, 116, alarm ? accent : 0x19a8);
  frame.fillCircle(120, 120, 106, flash ? coral : dark);
  if (!alarm) {
    for (unsigned i = 0; i <= seconds; ++i) {
      float angle = i * TWO_PI / 1200;
      frame.fillCircle(120 + lroundf(111 * sinf(angle)),
                       120 - lroundf(111 * cosf(angle)), 5, accent);
    }
  }
  char time[12];
  snprintf(time, sizeof(time), "%02u:%02u", seconds / 60, seconds % 60);
  postureIcon(standing, accent);
  label(standing ? "Stehen" : "Sitzen", 72, &FreeSansBold9pt7b, accent);
  label(time, 118, &FreeSansBold24pt7b, white);
  frame.drawRoundRect(52, 154, 136, 36, 18, accent);
  label(standing ? "Hinsetzen" : "Aufstehen", 172, &FreeSansBold9pt7b, accent);
  lcd.drawRGBBitmap(0, 0, frame.getBuffer(), 240, 240);
}

bool newPress(uint32_t now) {
  // Require a release between presses, including across the alarm boundary.
  static bool held = false;
  static uint32_t lastDown = 0;
  bool down = digitalRead(bootPin) == LOW;
  // Seeed uses the active-low interrupt as the press indicator.
  // The entire face is a button, so coordinates are unnecessary.
  if (digitalRead(D7) == LOW) {
    delay(2);
    if (digitalRead(D7) == LOW) {
      down = true;
      // Read the report to acknowledge the interrupt.
      uint8_t packet[5];
      if (Wire.requestFrom(touchAddress, sizeof packet) == sizeof packet) {
        Wire.readBytes(packet, sizeof packet);
        ++touchPackets;
      }
    }
  }
  if (down) {
    lastDown = now;
    if (!held) {
      held = true;
      return true;
    }
  } else if (now - lastDown >= 200) {
    held = false;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(bootPin, INPUT_PULLUP);
  pinMode(D7, INPUT_PULLUP);
  pinMode(D2, OUTPUT);
  digitalWrite(D2, HIGH); // Deselect microSD on shared SPI bus.
  analogWrite(D6, runningBrightness);
  Wire.begin();
  lcd.begin(40000000);
  static_assert(DISPLAY_ROTATION >= 0 && DISPLAY_ROTATION < 4);
  lcd.setRotation(DISPLAY_ROTATION);
  frame.setTextWrap(false);
  timer.start(millis());
}

void loop() {
  static unsigned previous = UINT_MAX;
  static bool lastFlash = false;
  const uint32_t now = millis();
  int command = Serial.read();
  if (command == 't') timer.start(now, 5000);
  if (command == 'r') timer.start(now);
  bool pressed = newPress(now) || command == 'p';
  static bool fullBrightness = false;
  timer.update(now, pressed);
  if (timer.alarm() != fullBrightness) {
    fullBrightness = timer.alarm();
    analogWrite(D6, fullBrightness ? 255 : runningBrightness);
  }
  unsigned seconds = timer.seconds(now);
  bool flash = timer.bright(now);
  if (pressed || seconds != previous || flash != lastFlash) {
    render(seconds, flash);
    previous = seconds;
    lastFlash = flash;
  }
  if (command == '?' || pressed || command == 't' || command == 'r') {
    Serial.printf("mode=%s seconds=%u alarm=%d flash=%d packets=%u irq=%d rotation=%d pwm=%u\n",
                  timer.standing() ? "Stehen" : "Sitzen", seconds, timer.alarm(), flash, touchPackets, digitalRead(D7),
                  DISPLAY_ROTATION, unsigned(ledcRead(D6)));
  }
  delay(10);
}
