# Dein Display: Anleitung

<img src="bilder/uhr.png" alt="Uhr mit Datum und Temperatur" width="230"> <img src="bilder/wetter.png" alt="Wetter jetzt, heute und morgen" width="230"> <img src="bilder/nacht.png" alt="Nachtmodus: nur die Uhrzeit in Orange" width="230">

Uhr, Wetter und Nachtmodus: So sieht es auf deinem Display aus.

## 1. Einstecken

Steck das Display mit einem USB-C-Kabel an ein USB-Netzteil. Nach ein paar Sekunden erscheint ein QR-Code.

## 2. App installieren

Installiere auf dem Handy die App **ESP BLE Provisioning**, für [iPhone](https://apps.apple.com/app/id1473590141) oder [Android](https://play.google.com/store/apps/details?id=com.espressif.provble). Schalte Bluetooth ein und erlaube der App, was sie fragt.

## 3. Ins WLAN bringen

1. Öffne die App und tippe auf **Provision New Device**.
2. Scanne den QR-Code auf dem Display.
3. Wähle euer WLAN aus und gib das Passwort ein.
4. Warte kurz. Wenn die Uhr erscheint, ist alles fertig.

**Wichtig:** Das Display kann nur WLAN mit **2,4 GHz**. Taucht euer WLAN nicht in der Liste auf, hilft die [Fehlersuche](technik.md#fehlersuche).

**Neues WLAN oder Umzug?** Steck das Display dort ein. Findet es sein altes WLAN 2 Minuten lang nicht, zeigt es von allein wieder den QR-Code.

## 4. Die Taste BOOT

| So drückst du | Das passiert |
|---|---|
| Kurz | Nächster Bildschirm: Uhr → Wetter → Info |
| Kurz, im Nachtmodus | Display wird 15 Sekunden hell |
| 5 Sekunden halten | WLAN wird gelöscht und neu eingerichtet. Ein Countdown warnt dich vorher; lass los, um abzubrechen. |

## 5. Alles einstellen

Öffne im Browser **http://leon.local**. Dein Handy muss im selben WLAN sein. Klappt das nicht, nimm die Zahlenadresse vom Info-Bildschirm, zum Beispiel `http://192.168.1.50`.

Dort stellst du ein:

- Ort für das Wetter
- wann der Nachtmodus beginnt und endet
- ob du Testversionen bekommst

Dort kannst du auch sofort nach einem Update suchen.

## 6. Updates

Die kommen über Nacht, von allein. Danach siehst du auf dem Display, was neu ist. Steht dort „Update wird installiert“, zieh den Stecker nicht heraus.

## 7. Wenn etwas nicht klappt

| Das siehst du | Das hilft |
|---|---|
| „WLAN weg“ unter der Uhr | Warte kurz. Das Display verbindet sich von allein wieder. |
| „Passwort falsch“ | Warte 10 Sekunden, dann scanne den QR-Code noch mal. |
| „Kein Wetter“ | Es versucht es gleich noch mal. Dauert es lange, prüf das Internet. |
| Das Display ist dunkel | Drück kurz die Taste. Bleibt es dunkel, probier ein anderes Netzteil. |

## 8. Wünsche

Im [Ideenkatalog](ideen.md) steht, was dein Display noch lernen kann. Kreuz an, was dir gefällt, und schick Stefan ein Foto davon.
