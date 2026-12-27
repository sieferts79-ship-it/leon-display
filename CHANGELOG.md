# Änderungen

Versionen folgen dem Muster `vHAUPT.NEBEN.FEHLER`, zum Beispiel `v1.2.0`.

## Unveröffentlicht

Noch nichts.

## v1.1.0

- Stoppuhr und Timer mit einer Block-Rakete, bedienbar mit der Taste und im Browser. Ist die Zeit um, gibt es ein Feuerwerk
- Laufende Zeiten überstehen einen Neustart und einen Stromausfall
- Einstellbar in der Weboberfläche: Zeiten an der Taste, Farbe der Rakete, beide Bildschirme an oder aus
- Automatische Updates warten, solange Timer oder Stoppuhr läuft
- Auf den Bildschirmen von Timer und Stoppuhr löscht langes Halten der Taste das WLAN nicht mehr

## v1.0.0

Erste reguläre Version.

- Repo, Ordnerstruktur und Dokumentation angelegt
- PlatformIO-Projekt und Testprogramm `hwtest` für Display und Hintergrundlicht
- WLAN-Einrichtung per Bluetooth mit QR-Code, automatischer Rückkehr zur Einrichtung nach 2 Minuten ohne WLAN und Zurücksetzen über die BOOT-Taste
- Updates über GitHub Releases mit Prüfsumme, Selbsttest, Rückfall auf die alte Version und den Kanälen „stabil“ und „beta“
- Hinweis „Neu in …“ nach einem Update
- Uhr mit Wochentag und Datum als Startbildschirm, läuft bei WLAN-Ausfall weiter
- Wetter von Open-Meteo als zweiter Bildschirm: jetzt, heute und morgen, voreingestellt für Berlin
- Aktuelle Temperatur auf der Uhr
- Weboberfläche unter `http://leon.local`: Ortssuche für das Wetter, Nachtzeiten, Update-Suche und Testversionen
- Anleitung mit Bildern und Ideenkatalog mit Zubehör und großem Touch-Display, beides auch als PDF
- Internetseite mit Web-Flasher und Dokumentation auf GitHub Pages
- Info-Bildschirm mit Version, Adresse, WLAN-Signal, Laufzeit und freiem Speicher
- Nachtmodus von 21:00 bis 06:30 Uhr: stark gedimmt und nur die Uhrzeit, ein Tastendruck macht 15 Sekunden hell
- Kurzer Druck auf die Taste wechselt den Bildschirm
- Uhrzeit wird direkt nach jeder WLAN-Verbindung abgeglichen
