#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GC9A01A.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include "Timer.h"
#include "Gesture.h"

constexpr uint8_t touchAddress = 0x2e, bootPin = 9;
constexpr uint8_t runningBrightness = 128; // 50% PWM
constexpr uint16_t green = 0x47ac, blue = 0x453f, coral = 0xfa64, white = 0xffff, dark = 0x0863;
Adafruit_GC9A01A lcd(D1, D3, -1);
GFXcanvas16 frame(240, 240);
Timer timer;
Preferences settings;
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
    unsigned arc = 720 * seconds / timer.totalSeconds();
    for (unsigned i = 0; i <= arc; ++i) {
      float angle = i * TWO_PI / 720;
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
  label(alarm ? "0,7 s halten" : timer.paused() ? "Weiter" : "Pause", 172, &FreeSansBold9pt7b, accent);
  if (timer.paused()) {
    frame.fillRect(114, 198, 4, 12, accent);
    frame.fillRect(122, 198, 4, 12, accent);
  }
  lcd.drawRGBBitmap(0, 0, frame.getBuffer(), 240, 240);
}

Action readInput(uint32_t now) {
  static Gesture gesture;
  static Gesture boot;
  if (digitalRead(D7) == LOW) {
    uint8_t packet[5];
    if (Wire.requestFrom(touchAddress, sizeof packet) == sizeof packet) {
      Wire.readBytes(packet, sizeof packet);
      ++touchPackets;
      if (packet[0] == 1 && packet[2] < 240 && packet[4] < 240)
        gesture.sample(now, packet[2], packet[4], DISPLAY_ROTATION);
    }
  }
  Action action = gesture.release(now);
  if (digitalRead(bootPin) == LOW) boot.sample(now, 0, 0, 0);
  Action button = boot.release(now);
  return button == Action::None ? action : button;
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
  if (settings.begin("desk-timer", false))
    timer.restore(settings.getUChar("minutes", 20));
  else
    Serial.println("Cannot open timer settings");
  timer.start(millis());
}

void loop() {
  static unsigned previous = UINT_MAX;
  static bool lastFlash = false;
  const uint32_t now = millis();
  int command = Serial.read();
  if (command == 't') timer.start(now, 5000);
  if (command == 'r') timer.start(now);
  Action action = readInput(now);
  if (command == 'p') action = Action::Tap;
  if (command == 'h') action = Action::Hold;
  if (command == '+') action = Action::More;
  if (command == '-') action = Action::Less;
  static bool fullBrightness = false;
  timer.update(now, action == Action::Hold);
  if (action == Action::Tap) timer.togglePause(now);
  if (action == Action::More || action == Action::Less) {
    const auto before = timer.minutes();
    timer.adjust(now, action == Action::More);
    if (before != timer.minutes() && settings.putUChar("minutes", timer.minutes()) != 1)
      Serial.println("Cannot save timer duration");
  }
  if (timer.alarm() != fullBrightness) {
    fullBrightness = timer.alarm();
    analogWrite(D6, fullBrightness ? 255 : runningBrightness);
  }
  unsigned seconds = timer.seconds(now);
  bool flash = timer.bright(now);
  if (action != Action::None || seconds != previous || flash != lastFlash || command == 'r' || command == 't') {
    render(seconds, flash);
    previous = seconds;
    lastFlash = flash;
  }
  if (command == '?' || action != Action::None || command == 't' || command == 'r') {
    Serial.printf("mode=%s seconds=%u alarm=%d flash=%d packets=%u irq=%d rotation=%d pwm=%u minutes=%u paused=%d\n",
                  timer.standing() ? "Stehen" : "Sitzen", seconds, timer.alarm(), flash, touchPackets, digitalRead(D7),
                  DISPLAY_ROTATION, unsigned(ledcRead(D6)), unsigned(timer.minutes()), timer.paused());
  }
  delay(10);
}
