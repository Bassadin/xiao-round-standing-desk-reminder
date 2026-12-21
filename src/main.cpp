#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GC9A01A.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include "Timer.h"
#include "Gesture.h"

constexpr uint8_t touchAddress = 0x2e, bootPin = 9;
constexpr uint8_t runningBrightness = 77; // 30% PWM
constexpr uint8_t pausedBrightness = 26;  // 10% PWM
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

void pauseOverlay() {
  // Blend rounded white bars directly into the RGB565 frame at 35% opacity.
  auto pixels = frame.getBuffer();
  for (int center : {79, 160}) {
    for (int y = 28; y < 212; ++y) {
      for (int x = center - 25; x <= center + 25; ++x) {
        int dx = max(0, abs(x - center) - 13);
        int dy = max(0, max(40 - y, y - 199));
        if (dx * dx + dy * dy > 12 * 12) continue;
        auto& pixel = pixels[y * 240 + x];
        int r = pixel >> 11, g = (pixel >> 5) & 63, b = pixel & 31;
        r += (31 - r) * 35 / 100;
        g += (63 - g) * 35 / 100;
        b += (31 - b) * 35 / 100;
        pixel = (r << 11) | (g << 5) | b;
      }
    }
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
  if (alarm) {
    label("Tippen oder", 164, &FreeSansBold9pt7b, accent);
    label("< wischen >", 186, &FreeSansBold9pt7b, accent);
  } else {
    frame.drawRoundRect(52, 154, 136, 36, 18, accent);
    label(timer.paused() ? "Weiter" : "Pause", 172, &FreeSansBold9pt7b, accent);
  }
  if (timer.paused()) pauseOverlay();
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
  if (!timer.asleep() && command == 't') timer.start(now, 5000);
  if (!timer.asleep() && command == 'r') timer.start(now);
  Action action = readInput(now);
  if (command == 'p') action = Action::Tap;
  if (command == 'h') action = Action::SwitchPhase;
  if (command == 'd') action = Action::Display;
  if (command == '+') action = Action::More;
  if (command == '-') action = Action::Less;
  static uint8_t brightness = runningBrightness;
  if (timer.asleep()) {
    // Consume the wake tap so it cannot change the saved pause state.
    action = (action == Action::Tap || action == Action::Display)
                 ? Action::Display : Action::None;
  }
  timer.update(now, action == Action::SwitchPhase);
  if (action == Action::Display) {
    timer.toggleDisplay(now);
    lcd.sendCommand(timer.asleep() ? GC9A01A_DISPOFF : GC9A01A_DISPON);
  }
  if (action == Action::Tap) timer.tap(now);
  if (action == Action::More || action == Action::Less) {
    const auto before = timer.minutes();
    timer.adjust(now, action == Action::More);
    if (before != timer.minutes() && settings.putUChar("minutes", timer.minutes()) != 1)
      Serial.println("Cannot save timer duration");
  }
  const uint8_t target = timer.asleep() ? 0 : timer.alarm() ? 255 :
                         timer.paused() ? pausedBrightness : runningBrightness;
  if (brightness != target) {
    brightness = target;
    if (brightness == 0) {
      ledcDetach(D6);
      pinMode(D6, OUTPUT);
      digitalWrite(D6, LOW);
    } else {
      // analogWrite reattaches LEDC after a wake.
      analogWrite(D6, brightness);
    }
  }
  unsigned seconds = timer.seconds(now);
  bool flash = timer.bright(now);
  if (!timer.asleep() && (action != Action::None || seconds != previous ||
      flash != lastFlash || command == 'r' || command == 't')) {
    render(seconds, flash);
    previous = seconds;
    lastFlash = flash;
  }
  if (command == '?' || action != Action::None || command == 't' || command == 'r') {
    Serial.printf("mode=%s seconds=%u alarm=%d flash=%d packets=%u irq=%d rotation=%d pwm=%u minutes=%u paused=%d off=%d\n",
                  timer.standing() ? "Stehen" : "Sitzen", seconds, timer.alarm(), flash, touchPackets, digitalRead(D7),
                  DISPLAY_ROTATION, timer.asleep() ? unsigned(digitalRead(D6)) : unsigned(ledcRead(D6)),
                  unsigned(timer.minutes()), timer.paused(), timer.asleep());
  }
  delay(10);
}
