# Stehtisch-Timer

Seeed Studio XIAO ESP32-C6 mit [Round Display 1,28″](https://www.seeedstudio.com/1-28-Round-Touch-Display-for-Seeed-Studio-XIAO-ESP32.html).

Beim Einschalten beginnt der Timer mit 20 Minuten Sitzen (blau). Ein Tipp auf das Display oder ein kurzer Druck auf BOOT wechselt jederzeit zwischen Sitzen und Stehen (grün). Jede neue Phase beginnt mit vollen 20 Minuten. Oben stehen Symbol und aktuelle Position, unten die nächste Aktion. Der Ring zeigt die verbleibende Zeit. Bei 00:00 blinkt die Anzeige rot, bis du wechselst. RESET startet wieder mit Sitzen.

Die Hintergrundbeleuchtung läuft während des Countdowns mit 50 % PWM an D6. Beim Alarm bleibt sie bis zum Wechsel auf voller Helligkeit. Bei Displayversionen mit Schalter für die Hintergrundbeleuchtung muss die Steuerung über D6 aktiviert sein.

## Wischgesten

| Geste | Wirkung |
| --- | --- |
| Nach oben wischen | Fünf Minuten zur Restzeit addieren. Bei 00:00 läuft die gleiche Position für fünf weitere Minuten. |
| Nach unten wischen | Fünf Minuten abziehen. Sind höchstens fünf Minuten übrig, beginnt der Alarm sofort. |
| Tippen | Zur anderen Position wechseln und mit 20 Minuten beginnen. |

Pro Wisch zählt ein Schritt. Die Gesamtdauer der aktuellen Phase ist auf 95 Minuten begrenzt, damit die Minutenanzeige zweistellig bleibt. Der Ring zeigt den verbleibenden Anteil der angepassten Phase. Die nächste Phase startet wieder mit 20 Minuten.

Mit `+` und `-` im seriellen Monitor lassen sich die beiden Zeitänderungen auch ohne Touchscreen testen.

## Bauen und flashen

Mit PlatformIO Core und angeschlossenem XIAO im Projektverzeichnis ausführen.

```fish
pio run
pio run -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

Der Port kann abweichen. Mit `pio device list` prüfen. Bei der Entwicklung wurde pioarduino 61.4.0 verwendet. Die URL in platformio.ini folgt dem stabilen Release.

## Schnelltest

Im seriellen Monitor startet `t` einmalig fünf Sekunden. Sobald der Alarm blinkt, auf das Display tippen. Die andere Position sollte bei 20:00 beginnen. `p` simuliert einen Tipp. `?` liefert den Status und die Anzahl gelesener Touchberichte seit dem Booten. `r` startet 20 Minuten in der aktuellen Position.

Die Drehung steht in `platformio.ini` unter `DISPLAY_ROTATION` (0 bis 3 in Vierteldrehungen). Die [Touchabfrage](https://github.com/Seeed-Studio/Seeed_Arduino_RoundDisplay/blob/main/src/lv_xiao_round_screen.h) nutzt D7 als aktives Low-Signal und liest den CHSC6X über I²C an Adresse 0x2e.

## Logiktest auf dem Rechner

```fish
mkdir -p .pio
g++ -std=c++17 -Iinclude tests/timer.cpp -o .pio/test-timer
.pio/test-timer
```
