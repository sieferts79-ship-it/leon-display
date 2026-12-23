# CLAUDE.md – Leon-Display

Dauerhafte Regeln für die Arbeit an diesem Repo. Persönliche Angaben und lokale Pfade stehen in `CLAUDE.local.md` und `.claude/SPEC.md`; beide sind nicht im Repo.

## Zusammenarbeit

- Oberfläche und Dokumentation auf Deutsch, Code und Kommentare auf Englisch.
- Entscheidungen kurz erklären, vor größeren Architekturänderungen fragen.
- In Phasen arbeiten. Jede Phase endet mit einer kurzen Testcheckliste für das Board; danach auf das OK warten.

## Öffentliches Repo

- Das Repo wird öffentlich, damit Geräte Releases ohne Token laden können. Alles hier so schreiben, als wäre es schon öffentlich.
- Niemals in Dateien, Commits oder Releases: Secrets, WLAN-Daten, Nachnamen, Wohnorte, Termine, private Links, lokale Pfade.
- WLAN-Daten und PoP liegen nur im NVS des Geräts, das WLAN-Passwort steht nie im Log.
- Fotos vor dem Commit prüfen: keine Personen, keine WLAN-Namen, kein lesbarer QR-Code, keine Standortdaten in den Metadaten.

## Technik

- Struktur: `src/` mit `display/`, `screens/`, `net/` (`wifi_prov`, `ota`, `weather`), `web/`, `settings/`; dazu `web/` (UI-Quellen), `site/` (GitHub Pages), `docs/`, `case/`.
- Vor jedem Commit an der Firmware: Build läuft, Firmware-Größe notieren.
- Funktionen aus dem Ideenkatalog immer als eigenes Bildschirm- oder Dienstmodul, in der Weboberfläche ein- und ausschaltbar.
- Robust vor Feature-reich: HTTP mit Timeout, Fehler nie fatal, kein `setInsecure()`.
- Ändert sich das Verhalten, die passende Datei in `docs/` und `CHANGELOG.md` im selben Commit anpassen.
