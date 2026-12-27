# Hardware

> **Teilweise geprüft (23.12.2026, Board 1).** „Vermutet“ stammt aus Verkäuferangaben oder von ähnlichen Boards. Ein Wert gilt erst, wenn in der Spalte „Geprüft“ steht, wie er bestimmt wurde.

## Board

| Merkmal | Wert | Geprüft |
|---|---|---|
| Hersteller | diymore, ESP32-Entwicklungsboard mit LCD | – |
| ESP32-Variante | ESP32-D0WD-V3, Revision 3.1, 2 Kerne, 240 MHz | `esptool` |
| Modul | offen, Aufdruck ablesen | – |
| Flash | 4 MB | `esptool` |
| PSRAM | keiner | Startmeldung der Originalfirmware |
| Sperren | keine Flash-Verschlüsselung, kein Secure Boot | `espefuse` |
| USB | USB-C mit CH340 als USB-Seriell-Wandler, 115200 Baud verwenden (ab 230400 traten Lesefehler auf) | Windows, `esptool` |
| Taster | Zwei: oben BOOT (GPIO0), darunter EN. EN ist der Reset-Eingang des Chips: Ein Druck startet das Board neu, die Firmware kann die Taste nicht abfragen | BOOT: Testprogramm am Board, EN: Beschriftung am Board |
| Abmessungen | offen, für das Gehäuse nachmessen | – |

## Display

| Merkmal | Wert | Geprüft |
|---|---|---|
| Diagonale | 1,96" laut Angabe, nachmessen | – |
| Controller | ST7789 | Testprogramm am Board |
| Auflösung und Ausrichtung | 170 × 320, Versatz 35 Pixel. Im Querformat (`setRotation(1)`) sitzt USB-C rechts | Testprogramm am Board |
| Hintergrundlicht per PWM dimmbar | ja, 5 kHz, von 100 % bis 1 % ohne Flackern | Testprogramm am Board |

## Pinbelegung

| Signal | GPIO | Geprüft |
|---|---|---|
| MOSI | 23 | Testprogramm am Board |
| SCLK | 18 | Testprogramm am Board |
| CS | 15 | aus der Originalfirmware gelesen |
| DC | 2 | aus der Originalfirmware gelesen |
| RST | 4 | aus der Originalfirmware gelesen |
| Hintergrundlicht | 32 | Testprogramm am Board |
| BOOT-Taste | 0 | Testprogramm am Board |

## Speicheraufteilung

Zwei gleich große App-Bereiche mit je 1984 KB für Updates mit Rückfall, dazu 20 KB für Einstellungen und 64 KB für Absturzberichte (`partitions.csv`). Diese Aufteilung lässt sich nur per USB ändern, nicht per Update aus der Ferne.

## Freie Pins für Erweiterungen

Offen. Gesucht sind Pins für I²C (Sensoren), WS2812, Touch-Flächen und weitere Tasten.

## So wird geprüft

1. Board anstecken und Chip, Flash und PSRAM mit `esptool` auslesen.
2. Aufdrucke auf Modul und Platine ablesen.
3. Testprogramm `hwtest` (Farbflächen, Text, Dimmung) flashen und das Bild vergleichen: `pio run -e hwtest -t upload`
