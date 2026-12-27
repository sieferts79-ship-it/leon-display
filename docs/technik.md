# Technik

Für alle, die das Display betreuen, reparieren oder daran mitbauen.

## Hardware und Strom

- Board und Pinbelegung: [hardware.md](hardware.md)
- Versorgung: 5 V über USB-C, Netzteil mit mindestens 1 A empfohlen

## Netzwerk

- **Nur 2,4 GHz.** Bei einem gemeinsamen WLAN-Namen für 2,4 und 5 GHz (Mesh, Band-Steering) klappt es meist trotzdem. Falls nicht, für die Einrichtung 5 GHz kurz abschalten oder ein 2,4-GHz-Gastnetz nutzen. In einem Gastnetz ist die Weboberfläche vom Heimnetz aus oft nicht erreichbar.
- **WPA3:** Den Router auf WPA2 oder den gemischten Modus WPA2/WPA3 stellen, wenn die Verbindung mit reinem WPA3 scheitert.
- **Eingehend:** Das Gerät ist nur im Heimnetz erreichbar, über `http://leon.local` (mDNS) und seine IP-Adresse. Am Router ist keine Portfreigabe nötig. Die Seite hat keinen Login: Jeder im selben WLAN kann die Einstellungen ändern, WLAN-Daten zeigt sie nicht. Sind zwei Displays im selben Netz, heißt das zweite `leon-2.local`.

Das Gerät ruft diese Server auf:

| Server | Wofür |
|---|---|
| NTP-Pool | Uhrzeit |
| `api.open-meteo.com` | Wetter |
| `geocoding-api.open-meteo.com` | Ortssuche |
| `api.github.com` | Suche nach neuen Versionen |
| `github.com` und Downloadserver unter `githubusercontent.com` | Download von Updates |

An Open-Meteo gehen nur der Suchbegriff bzw. die Koordinaten des eingestellten Orts. Wie bei jedem Abruf sehen die Server die öffentliche IP-Adresse des Anschlusses.

## Einrichtung per Bluetooth

- Ohne gespeichertes WLAN startet die Einrichtung über Bluetooth LE für die App „ESP BLE Provisioning“ von Espressif.
- Das Gerät heißt `LEON_` plus die letzten vier Stellen seiner MAC-Adresse. Der QR-Code enthält Namen und Geheimcode (PoP). Den Code erzeugt jedes Gerät beim ersten Start zufällig selbst.
- Ist das gespeicherte WLAN nach dem Start 2 Minuten nicht erreichbar, startet die Einrichtung automatisch. Im Hintergrund versucht das Gerät etwa alle 30 Sekunden, sich mit dem alten WLAN zu verbinden, solange kein Handy verbunden ist.
- Neue WLAN-Daten ersetzen die alten erst, wenn die Verbindung damit geklappt hat. Ein Tippfehler im Passwort löscht das alte WLAN also nicht.
- Es kann immer nur ein Handy verbunden sein. Nach einem Fehlversuch trennt das Gerät die Verbindung nach 10 Sekunden, ein untätiges Handy nach 5 Minuten. Erst danach lässt sich der QR-Code wieder scannen.
- Fällt das WLAN im laufenden Betrieb aus, verbindet sich das Gerät von allein wieder. Die Einrichtung startet dann erst nach einem Neustart.
- Nach der Einrichtung schaltet das Gerät Bluetooth ab und gibt den Speicher frei.

## Uhrzeit

- Die Uhrzeit kommt per NTP, direkt nach jeder WLAN-Verbindung und danach regelmäßig. Sommer- und Winterzeit stellt das Gerät selbst um.
- Die Uhr erscheint 4 Sekunden nach dem Verbinden. Fehlt die Uhrzeit noch, steht dort „--:--“.
- Fällt das WLAN aus, läuft die Uhr weiter und zeigt unten „WLAN weg“. Nach einem Stromausfall braucht sie einmal Internet, denn das Board hat keine Batterie.

## Wetter

- Das Gerät holt alle 30 Minuten das aktuelle Wetter und die Vorhersage von Open-Meteo. Voreingestellt ist Berlin.
- Klappt ein Abruf nicht, bleibt der letzte Stand stehen. Es versucht es nach 1 Minute wieder, danach in immer größeren Abständen bis 15 Minuten.
- Oben rechts steht der Zeitpunkt des letzten Abrufs. Ab einer Stunde wird er orange.
- Die Temperatur auf der Uhr verschwindet, wenn sie älter als 2 Stunden ist.

## Stoppuhr und Timer

- Beide laufen im Hintergrund weiter, auch ohne WLAN. Nach einem Neustart oder Stromausfall machen sie weiter, sobald die Uhrzeit per NTP da ist. Dafür speichert das Gerät bei jedem Tastendruck Start und Ende im NVS. War die Uhrzeit beim Start unbekannt und kam auch danach nicht, geht die laufende Zeit bei einem Neustart verloren.
- Ist der Timer während eines Stromausfalls abgelaufen, erscheint das Feuerwerk noch bis 10 Minuten nach dem Ende.
- Das Feuerwerk läuft eine Minute, danach steht dort „FERTIG!“ mit der vergangenen Zeit. Nach 30 Minuten kommt der vorherige Bildschirm zurück.
- Im Nachtmodus steht die laufende Zeit klein unter der Uhr, und das Feuerwerk ist gedimmt.
- Automatische Updates warten, solange etwas läuft. Die Suche in der Weboberfläche geht trotzdem.
- Auf diesen beiden Bildschirmen löscht langes Halten der Taste das WLAN nicht.

## Nachtmodus

- Von 21:00 bis 06:30 Uhr ist das Display stark gedimmt und zeigt nur die Uhrzeit. Der erste Tastendruck macht es hell, 15 Sekunden nach dem letzten Druck wird es wieder dunkel.
- Direkt nach dem Einstecken und nach der WLAN-Einrichtung bleibt es ebenfalls 15 Sekunden hell. Der QR-Code ist nie gedimmt.
- Kommt nachts ein Update, bleibt das Display dunkel. „Neu in …“ erscheint erst am Morgen oder nach einem Tastendruck.

## Updates

1. Das Gerät fragt beim Start, täglich gegen 03:30 Uhr und auf Knopfdruck nach dem neuesten GitHub-Release.
2. Gibt es eine neuere Version, lädt es `firmware.bin` über HTTPS. Zertifikate werden geprüft.
3. Größe und SHA-256-Prüfsumme müssen stimmen, sonst bleibt die alte Version aktiv.
4. Die neue Version landet im zweiten App-Bereich des Flash-Speichers, dann startet das Gerät neu.

**Kanäle:** „stabil“ (Standard) nimmt nur reguläre Releases, „beta“ auch Vorabversionen.

**Rollback:** Eine neue Version gilt erst nach einem Selbsttest als bestätigt: Das Display läuft, und das WLAN ist 60 Sekunden am Stück verbunden. Stürzt sie vorher ab oder schafft sie den Test nicht in 10 Minuten, startet wieder die alte Version. Das gilt auch, wenn vor dem Ende des Selbsttests der Strom ausfällt. Eine Version, die dreimal scheitert, wird nicht noch einmal installiert.

Der Rückfall nach einem Absturz ist am Board geprüft (`pio run -e broken`).

## Notfall-Flashen im Browser

Für ein neues Board oder ein Display, das nicht mehr startet: <https://sieferts79-ship-it.github.io/leon-display/>

Die Installation löscht alles, auch WLAN und Einstellungen. Danach beginnt die Einrichtung von vorn. Die Seite bietet das neueste reguläre Release an, solange es keines gibt, die neueste Testversion.

1. Computer mit Chrome oder Edge verwenden. Firefox, Safari und Handys eignen sich nicht.
2. Display mit einem USB-**Datenkabel** anstecken. Reine Ladekabel funktionieren nicht.
3. Seite öffnen, auf „Installieren“ klicken und den Anschluss wählen, meist „USB-SERIAL CH340“. Dann „Install Leon-Display“ und „Install“ wählen.
4. Fehlt der Anschluss, den CH340-Treiber installieren.
5. Startet die Installation nicht, BOOT gedrückt halten, das Kabel neu einstecken und dann loslassen.

## Gespeicherte Daten und Zurücksetzen

WLAN-Daten, Geheimcode und Einstellungen liegen nur im NVS-Speicher des Geräts. Sie sind dort nicht verschlüsselt: Wer das Gerät in der Hand hat, kann sie auslesen.

- **Nur WLAN löschen:** BOOT 5 Sekunden halten.
- **Alles löschen:** im [Web-Flasher](#notfall-flashen-im-browser) neu installieren. Das vor dem Weitergeben tun.

## Fehlersuche

| Symptom | Mögliche Ursache | Lösung |
|---|---|---|
| QR-Code bleibt stehen | Falsches Passwort, 5-GHz-WLAN oder reines WPA3 | Einrichtung wiederholen, Router-Einstellungen prüfen (siehe [Netzwerk](#netzwerk)) |
| App findet das Gerät nicht | Bluetooth aus, Berechtigung fehlt oder Namensfilter in der App | Bluetooth und Berechtigungen einschalten, Filter in den App-Einstellungen leeren |
| Kein Wetter oder alter Zeitstempel | Kein Internet, Open-Meteo gestört oder kein Ort gewählt | Ort in der Weboberfläche prüfen, 30 Minuten warten |
| `leon.local` nicht erreichbar | Handy in einem anderen Netz oder mDNS nicht unterstützt | Gleiches WLAN nutzen, IP-Adresse vom Info-Bildschirm eingeben |
| Update hängt | WLAN schwach oder Download abgebrochen | 10 Minuten warten, dann neu einstecken; die alte Version sollte starten |
| Display dunkel | Nachtmodus, Netzteil oder Kabel | Taste drücken, anderes Netzteil und Kabel probieren |
| Startet immer wieder neu | Netzteil zu schwach oder Firmware defekt | Anderes Netzteil probieren, dann Notfall-Flashen |

## Mitbauen

Der Aufbau des Quellcodes steht in [`src/README.md`](../src/README.md), Änderungen im [Changelog](../CHANGELOG.md).
