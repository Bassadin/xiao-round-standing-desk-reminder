# Stehtisch-Timer

Seeed Studio XIAO ESP32-C6 mit [Round Display 1,28″](https://www.seeedstudio.com/1-28-Round-Touch-Display-for-Seeed-Studio-XIAO-ESP32.html).

Der Countdown startet beim Einschalten. Der Ring zeigt die verbleibende Zeit. Nach 20 Minuten blinkt die Anzeige im Sekundentakt. Ein Tipp auf die gesamte Displayfläche oder ein kurzer Druck auf BOOT startet dann die nächsten 20 Minuten. Während des Countdowns bleiben beide Eingaben wirkungslos. RESET startet das Board jederzeit neu.

Die Hintergrundbeleuchtung läuft während des Countdowns mit 70 % PWM an D6. Beim Alarm bleibt sie bis zum Neustart auf voller Helligkeit. Bei Displayversionen mit Schalter für die Hintergrundbeleuchtung muss die Steuerung über D6 aktiviert sein.

## Bauen und flashen

Mit PlatformIO Core und angeschlossenem XIAO im Projektverzeichnis ausführen.

```fish
pio run
pio run -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

Der Port kann abweichen. Mit `pio device list` prüfen. Bei der Entwicklung wurde pioarduino 61.4.0 verwendet. Die URL in platformio.ini folgt dem stabilen Release.

## Schnelltest

Im seriellen Monitor startet `t` einmalig fünf Sekunden. Sobald der Alarm blinkt, auf das Display tippen. Die Anzeige sollte wieder bei 20:00 beginnen. `?` liefert den Status und die Anzahl gelesener Touchberichte seit dem Booten. `r` startet sofort wieder 20 Minuten.

Die Drehung steht in `platformio.ini` unter `DISPLAY_ROTATION` (0 bis 3 in Vierteldrehungen). Die [Touchabfrage](https://github.com/Seeed-Studio/Seeed_Arduino_RoundDisplay/blob/main/src/lv_xiao_round_screen.h) nutzt D7 als aktives Low-Signal und liest den CHSC6X über I²C an Adresse 0x2e.

## Logiktest auf dem Rechner

```fish
mkdir -p .pio
g++ -std=c++17 -Iinclude tests/timer.cpp -o .pio/test-timer
.pio/test-timer
```
