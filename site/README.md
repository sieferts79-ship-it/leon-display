# Internetseite

Quellen der Seite auf GitHub Pages: https://sieferts79-ship-it.github.io/leon-display/

| Datei | Inhalt |
|---|---|
| `index.html` | Startseite mit Links und Web-Flasher |
| `doc.html` | Rahmen für die Dokumente aus `docs/` |
| `style.css` | Aussehen |

`tools/build_site.py` baut daraus die fertige Seite: Es wandelt `docs/*.md` in HTML um, legt `factory.bin` aus dem Release dazu und lädt [ESP Web Tools](https://github.com/esphome/esp-web-tools) in fester Version mit Prüfsumme.

Der Ablauf `.github/workflows/pages.yml` veröffentlicht die Seite nach jedem Release und nach Änderungen an Doku oder Seite. Angeboten wird das neueste reguläre Release, solange es keines gibt, die neueste Testversion.

Lokal ansehen:

```
pip install markdown==3.11.4
gh release download v0.1.0-beta.4 --dir release
python tools/build_site.py v0.1.0-beta.4 release _site
python -m http.server -d _site 8000
```
