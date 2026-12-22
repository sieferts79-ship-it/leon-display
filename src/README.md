# Firmware

Noch kein Code. Geplante Module:

| Ordner | Aufgabe |
|---|---|
| `display/` | Ansteuerung des LCD, Helligkeit, Schriften, Farbschemata |
| `screens/` | Ein Modul je Bildschirm mit gemeinsamer Schnittstelle: Uhr, Wetter, Countdown, Info |
| `net/` | `wifi_prov` (Einrichtung per Bluetooth), `ota` (Updates), `weather` (Open-Meteo) |
| `web/` | Webserver und Schnittstelle für die Einstellungen |
| `settings/` | Einstellungen im NVS mit Standardwerten und Versionsnummer |

Neue Funktionen kommen als eigenes Modul dazu und lassen sich in der Weboberfläche ein- und ausschalten.
