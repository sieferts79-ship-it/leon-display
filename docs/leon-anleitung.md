# Dein Display: Anleitung

> **Entwurf für Version 1.** Die Firmware ist noch in Arbeit. Bilder folgen.

## 1. Einstecken

Steck das Display mit einem USB-C-Kabel an ein USB-Netzteil. Nach ein paar Sekunden erscheint ein QR-Code.

<!-- Bild: Display mit QR-Code (Code unkenntlich machen) -->

## 2. App installieren

Installiere auf dem Handy die App **ESP BLE Provisioning** (App Store oder Google Play). Schalte Bluetooth ein.

## 3. Ins WLAN bringen

1. Öffne die App und tippe auf **Provision New Device**.
2. Scanne den QR-Code auf dem Display.
3. Wähle euer WLAN aus und gib das Passwort ein.
4. Warte kurz. Wenn die Uhr erscheint, ist alles fertig.

**Wichtig:** Das Display kann nur WLAN mit **2,4 GHz**. Taucht euer WLAN nicht in der Liste auf, hilft die [Fehlersuche](technik.md#fehlersuche).

**Neues WLAN oder Umzug?** Findet das Display sein WLAN 2 Minuten lang nicht, zeigt es von allein wieder den QR-Code.

## 4. Die Taste

| So drückst du | Das passiert |
|---|---|
| Kurz | Nächster Bildschirm: Uhr → Wetter → Info |
| Kurz, im Nachtmodus | Display wird 15 Sekunden hell |
| 5 Sekunden halten | WLAN wird gelöscht und neu eingerichtet. Ein Countdown warnt dich vorher; lass los, um abzubrechen. |

## 5. Alles einstellen

Öffne im Browser **http://leon.local**. Dein Handy muss im selben WLAN sein.

Dort stellst du ein:

- Ort für das Wetter
- wann der Nachtmodus beginnt und endet
- ob du Testversionen bekommst

Dort kannst du auch sofort nach einem Update suchen.

Klappt die Adresse nicht, nimm die Zahlenadresse vom Info-Bildschirm, zum Beispiel `http://192.168.1.50`.

## 6. Updates

Die kommen über Nacht, von allein. Danach siehst du auf dem Display, was neu ist. Steht dort „Update wird installiert“, zieh den Stecker nicht heraus.

## 7. Eigenes Gehäuse drucken

Die Druckdateien liegen später im Ordner [`case`](../case/README.md). Die STL-Datei kannst du in [Tinkercad](https://www.tinkercad.com/) öffnen, verändern und dann für deinen 3D-Drucker vorbereiten.

## 8. Wünsche

Im [Ideenkatalog](ideen.md) steht, was das Display noch lernen könnte. Kreuz an, was dir gefällt, und schick Stefan ein Foto davon.
