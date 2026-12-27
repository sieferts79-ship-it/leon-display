# Firmware

Fertig sind bisher `display/`, `input/`, `dev/` sowie WLAN-Einrichtung, Uhrzeit, Updates und Wetter in `net/` und der Webserver in `web/`. `settings/` und `screens/` (Verbindung, Update, Uhr, Wetter, Info) sind angefangen. Der Rest ist geplant.

| Ordner | Aufgabe |
|---|---|
| `display/` | Ansteuerung des LCD, Helligkeit, Nachtmodus, Schriften, Farbschemata |
| `screens/` | Ein Modul je Bildschirm mit gemeinsamer Schnittstelle: Uhr, Wetter, Info |
| `net/` | `wifi_prov` (Einrichtung per Bluetooth), `ota` (Updates), `weather` und `places` (Open-Meteo), `http` (Abrufe) |
| `web/` | Webserver und Schnittstelle für die Einstellungen, siehe [`web/README.md`](../web/README.md) |
| `timer/` | Stoppuhr und Timer: Zeitlogik und Speicherung, ohne Anzeige |
| `input/` | BOOT-Taste: kurz drücken und halten |
| `dev/` | Testbefehle über die serielle Schnittstelle, nur in der Umgebung `dev` |
| `settings/` | Einstellungen im NVS mit Standardwerten und Versionsnummer |

Ein neuer Bildschirm braucht zwei Funktionen (`revision` und `draw`, siehe `screens/page.h`) und eine Zeile in `screens/pages.cpp`. Seiten mit eigener Tastenbedienung oder Schalter haben zusätzlich `hold`, `release` und `enabled`. Bewegte Bilder zeichnet `display/band` ohne Flackern in Streifen.

Neue Funktionen kommen als eigenes Modul dazu und lassen sich in der Weboberfläche ein- und ausschalten.
