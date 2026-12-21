# Stehtisch-Timer

Seeed Studio XIAO ESP32-C6 mit [Round Display 1,28″](https://www.seeedstudio.com/1-28-Round-Touch-Display-for-Seeed-Studio-XIAO-ESP32.html).

Beim Einschalten beginnt der Timer mit Sitzen (blau). Stehen ist grün. Oben stehen Symbol und aktuelle Position, unten die Aktion. Der Ring zeigt die verbleibende Zeit. Bei 00:00 blinkt die Anzeige rot. RESET startet wieder mit Sitzen und der gespeicherten Dauer.

Die Hintergrundbeleuchtung läuft während des Countdowns mit 30 % PWM an D6. In der Pause sinkt sie auf 10 %. Zwei große weiße Balken mit 35 % Deckkraft liegen über der eingefrorenen Anzeige. Beim Fortsetzen verschwinden die Balken und die Helligkeit kehrt auf 30 % zurück. Beim Alarm leuchtet das Display mit voller Helligkeit. Bei Displayversionen mit Schalter für die Hintergrundbeleuchtung muss die Steuerung über D6 aktiviert sein.

## Bedienung

| Geste | Wirkung |
| --- | --- |
| Nach oben wischen | Fünf Minuten zur Restzeit addieren. Bei 00:00 läuft die gleiche Position für fünf weitere Minuten. |
| Nach unten wischen | Fünf Minuten abziehen. Sind höchstens fünf Minuten übrig, beginnt der Alarm sofort. |
| Kurz tippen oder BOOT kurz drücken | Laufende Phase pausieren oder fortsetzen. Beim Alarm zur anderen Position wechseln und die volle gespeicherte Dauer starten. |
| Nach links oder rechts wischen | Beim Loslassen zur anderen Position wechseln und mit voller Dauer beginnen, auch aus der Pause oder dem Alarm heraus. |
| Display oder BOOT 2 Sekunden halten | Anzeige und Hintergrundbeleuchtung ausschalten und Restzeit einfrieren. |
| Bei dunklem Display kurz tippen oder BOOT kurz drücken | Anzeige wieder einschalten. Ein vorher laufender Timer läuft weiter, ein pausierter bleibt pausiert. |

Im ausgeschalteten Zustand liegt D6 fest auf LOW. Leuchtet die Hintergrundbeleuchtung weiter, prüfe bei Platinen mit zweifachem DIP-Schalter, ob der Schalter für D6 auf ON steht. Siehe [Seeeds Hardwarehinweise](https://wiki.seeedstudio.com/seeedstudio_round_display_usage/).

Die gemeinsame Dauer für beide Positionen beträgt anfangs 20 Minuten. Jeder Wisch ändert sie um fünf Minuten im Bereich von 5 bis 95 Minuten. Der ESP speichert Änderungen im Flash. Bereits verstrichene Zeit bleibt berücksichtigt. Bei 17:30 von 20 Minuten erhöht ein Wisch nach oben die Restzeit auf 22:30 und die nächste Phase startet bei 25:00. An den Grenzen bleibt ein weiterer Wisch in dieselbe Richtung wirkungslos.

Mit `+` und `-` im seriellen Monitor lassen sich die beiden Zeitänderungen auch ohne Touchscreen testen. `d` schaltet die Anzeige aus oder ein.

## Bauen und flashen

Mit PlatformIO Core und angeschlossenem XIAO im Projektverzeichnis ausführen.

```fish
pio run
pio run -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

Der Port kann abweichen. Mit `pio device list` prüfen. Bei der Entwicklung wurde pioarduino 61.4.0 verwendet. Die URL in platformio.ini folgt dem stabilen Release.

## Schnelltest

Im seriellen Monitor startet `t` einmalig fünf Sekunden. Sobald der Alarm blinkt, kurz tippen oder seitlich über das Display wischen. Die andere Position sollte mit der gespeicherten Dauer beginnen. `p` simuliert einen Tipp, `h` einen horizontalen Wisch. `?` liefert den Status und die Anzahl gelesener Touchberichte seit dem Booten. `r` startet die aktuelle Position mit der gespeicherten Dauer neu.

Die Drehung steht in `platformio.ini` unter `DISPLAY_ROTATION` (0 bis 3 in Vierteldrehungen). Die [Touchabfrage](https://github.com/Seeed-Studio/Seeed_Arduino_RoundDisplay/blob/main/src/lv_xiao_round_screen.h) nutzt D7 als aktives Low-Signal und liest den CHSC6X über I²C an Adresse 0x2e.

## Logiktest auf dem Rechner

```fish
mkdir -p .pio
g++ -std=c++17 -Iinclude tests/timer.cpp -o .pio/test-timer
.pio/test-timer
```
