# Leon-Display

Ein Nachttisch-Display auf einem ESP32-Board mit kleinem LCD: Uhr, Wetter, Stoppuhr, Timer und Nachtmodus. Eingerichtet wird es per Handy (Bluetooth), eingestellt im Browser, und Updates holt es sich selbst über GitHub Releases. Es braucht kein Cloud-Konto und keinen API-Schlüssel.

> **Stand:** Version 1.1 ist veröffentlicht: WLAN-Einrichtung, Updates, Uhr, Wetter, Stoppuhr, Timer, Info-Bildschirm, Nachtmodus und Weboberfläche. Das Gehäuse fehlt noch. Anleitungen und Installation über USB im Browser: **https://sieferts79-ship-it.github.io/leon-display/**

## Dokumentation

| Dokument | Für wen |
|---|---|
| [Anleitung](docs/leon-anleitung.md) | Alle, die das Display benutzen |
| [Ideenkatalog](docs/ideen.md) | Wünsche für spätere Versionen, zum Ankreuzen |
| [Technik](docs/technik.md) | Netzwerk, Updates, Notfall-Flashen, Fehlersuche |
| [Hardware](docs/hardware.md) | Board, Display, Pinbelegung |
| [Änderungen](CHANGELOG.md) | Was in welcher Version neu ist |

## Aufbau des Repos

| Ordner | Inhalt |
|---|---|
| [`src/`](src/README.md) | Firmware (C++, Arduino-ESP32) |
| [`web/`](web/README.md) | Quellen der Weboberfläche, werden in die Firmware eingebettet |
| [`docs/`](docs/index.md) | Dokumentation, auch auf [GitHub Pages](https://sieferts79-ship-it.github.io/leon-display/) |
| [`site/`](site/README.md) | Internetseite mit Web-Flasher |
| [`case/`](case/README.md) | Gehäuse für den 3D-Drucker |

## Bauen

PlatformIO mit Arduino-ESP32 3.3.13 (Plattform pioarduino). Unter Windows in PowerShell bauen, Git Bash wird nicht unterstützt. Der erste Build übersetzt auch die ESP-IDF-Bibliotheken und dauert deshalb länger.

| Befehl | Wofür |
|---|---|
| `pio run -e leon -t upload` | Firmware für das Gerät |
| `pio run -e dev -t upload` | Firmware mit Testbefehlen über die serielle Schnittstelle |
| `pio run -e hwtest -t upload` | Test für Display und Hintergrundlicht |

## Datenschutz

- WLAN-Daten und Einstellungen liegen nur im Speicher des Geräts, nicht in diesem Repo.
- Die Weboberfläche ist nur im Heimnetz erreichbar und hat keinen Login.
- Welche Server das Gerät anspricht, steht in [docs/technik.md](docs/technik.md#netzwerk).

## Quellen und Lizenz

Wetterdaten: [Open-Meteo](https://open-meteo.com/) (CC BY 4.0).

Für dieses Repo ist noch keine Lizenz festgelegt.
