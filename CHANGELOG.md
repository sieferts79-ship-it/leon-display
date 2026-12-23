# Änderungen

Versionen folgen dem Muster `vHAUPT.NEBEN.FEHLER`, zum Beispiel `v1.2.0`.

## Unveröffentlicht

- Repo, Ordnerstruktur und Dokumentation angelegt
- PlatformIO-Projekt und Testprogramm `hwtest` für Display und Hintergrundlicht
- WLAN-Einrichtung per Bluetooth mit QR-Code, automatischer Rückkehr zur Einrichtung nach 2 Minuten ohne WLAN und Zurücksetzen über die BOOT-Taste
- Updates über GitHub Releases mit Prüfsumme, Selbsttest, Rückfall auf die alte Version und den Kanälen „stabil“ und „beta“
- Hinweis „Neu in …“ nach einem Update
- Uhr mit Wochentag und Datum als Startbildschirm, läuft bei WLAN-Ausfall weiter
- Wetter von Open-Meteo als zweiter Bildschirm: jetzt, heute und morgen, voreingestellt für Berlin
- Aktuelle Temperatur auf der Uhr
- Kurzer Druck auf die Taste wechselt den Bildschirm
- Uhrzeit wird direkt nach jeder WLAN-Verbindung abgeglichen
