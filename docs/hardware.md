# Hardware

> **Noch nichts am Board geprüft.** „Vermutet“ stammt aus Verkäuferangaben oder von ähnlichen Boards. Ein Wert gilt erst, wenn in der Spalte „Geprüft“ steht, wie er bestimmt wurde.

## Board

| Merkmal | Wert | Geprüft |
|---|---|---|
| Hersteller | diymore, ESP32-Entwicklungsboard mit LCD | – |
| ESP32-Variante und Modul | offen | – |
| Flash | vermutet 4 MB | – |
| PSRAM | offen | – |
| USB | USB-C mit CH340 als USB-Seriell-Wandler (Angabe) | – |
| Taster | vermutet BOOT (GPIO0) und EN | – |
| Abmessungen | offen, für das Gehäuse nachmessen | – |

## Display

| Merkmal | Wert | Geprüft |
|---|---|---|
| Diagonale | 1,96" laut Angabe, nachmessen | – |
| Controller | vermutet ST7789 | – |
| Auflösung und Ausrichtung | offen | – |
| Hintergrundlicht per PWM dimmbar | offen, nötig für den Nachtmodus | – |

## Pinbelegung

| Signal | GPIO | Geprüft |
|---|---|---|
| MOSI | offen | – |
| SCLK | offen | – |
| CS | offen | – |
| DC | offen | – |
| RST | offen | – |
| Hintergrundlicht | offen | – |
| BOOT-Taste | vermutet 0 | – |

## Freie Pins für Erweiterungen

Offen. Gesucht sind Pins für I²C (Sensoren), WS2812, Touch-Flächen und weitere Tasten.

## So wird geprüft

1. Board anstecken und Chip, Flash und PSRAM mit `esptool` auslesen.
2. Aufdrucke auf Modul und Platine ablesen.
3. Testprogramm mit Farbflächen, Text und Dimmung flashen und das Bild vergleichen.
