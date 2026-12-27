# Weboberfläche

`index.html` ist die Einstellungsseite `http://leon.local`, mit CSS und JavaScript in einer Datei.

- `tools/embed_web.py` komprimiert sie beim Bauen und bettet sie in die Firmware ein. Ein Update aktualisiert damit auch die Oberfläche.
- Für Handys gestaltet, hell und dunkel, ohne externe Schriften, Skripte oder CDNs.
- Bereiche: Timer, Stoppuhr, deren Einstellungen, Wetter, Nachtmodus, Updates, Wünsche. Anzeigename, Farbschemata und automatischer Bildschirmwechsel folgen später.

## Schnittstelle

Der Server steht in `src/web/server.cpp`. Antworten sind JSON.

| Aufruf | Zweck |
|---|---|
| `GET /api/state` | Einstellungen, Version und Stand des Updates |
| `POST /api/settings` | Einstellungen ändern, einzelne Felder reichen: `place`, `night`, `nightFrom`, `nightTo` (Minuten seit Mitternacht), `beta`, `timers`, `presets` (Liste von Minuten), `rocket` (Nummer der Farbe) |
| `GET /api/timer` | Stand von Timer und Stoppuhr, Zeiten in Millisekunden |
| `POST /api/timer` | `action`: `start` (mit `minutes`, 1 bis 180), `toggle`, `cancel`, `stopwatch-toggle`, `stopwatch-reset` |
| `GET /api/places?q=…` | Orte nach Namen suchen |
| `POST /api/update` | Sofort nach einem Update suchen |

`POST` braucht `Content-Type: application/json`. Der Server antwortet nur unter `leon.local` oder seiner IP-Adresse, damit fremde Webseiten ihn nicht über den Browser ansprechen können.
