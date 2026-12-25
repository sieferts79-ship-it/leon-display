"""Build docs/leon-display.pdf (guide and idea catalogue) with a local Chrome or Edge.

Needs: pip install markdown==3.11.4 segno==1.6.6. Run it after changes to either document.
"""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

import segno

from build_site import DOCS, PDF, ROOT, render

SITE = "https://sieferts79-ship-it.github.io/leon-display/"
BROWSERS = (
    "chrome",
    "msedge",
    "C:/Program Files/Google/Chrome/Application/chrome.exe",
    "C:/Program Files (x86)/Google/Chrome/Application/chrome.exe",
    "C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe",
)
LINES = '<div class="line"></div>'


def online_link(match):
    """Inside the PDF, links to other documents lead to the website."""
    path, _, anchor = match[1].partition("#")
    if path.removesuffix(".md") not in DOCS:
        return match[0]
    return f'href="{SITE}{path.removesuffix(".md")}.html{"#" + anchor if anchor else ""}"'


def body_of(name):
    body = re.sub(r'href="([^"]*)"', online_link, render(name)[1])
    body = body.replace("<td>☐</td>", '<td class="box">☐</td>')
    body = re.sub(r"\d+(–\d+)? €", r'<span class="price">\g<0></span>', body)
    return body.replace("<li>&nbsp;</li>", f"<li>{LINES}</li>").replace("<p>&nbsp;</p>", LINES * 4)


def qr(target, caption):
    code = segno.make(target, error="m").svg_inline(scale=1, border=2, omitsize=True)
    return f'<div class="qr">{code}{caption}</div>'


def guide():
    """On paper a link needs a QR code."""
    body = body_of("leon-anleitung")
    apps = re.findall(r'href="(https://(?:apps|play)[^"]*)"', body)
    if len(apps) != 2 or body.count("<h2 id=\"3-") != 1:
        sys.exit("The guide has changed, adapt the QR codes")
    codes = f'<div class="codes">{qr(apps[0], "iPhone")}{qr(apps[1], "Android")}</div>'
    return body.replace('<h2 id="3-', codes + '<h2 id="3-') + f'<div class="codes">{qr(SITE, "Alles auch online")}</div>'


def main():
    browser = next((b for b in (shutil.which(b) or b for b in BROWSERS) if pathlib.Path(b).exists()), None)
    if not browser:
        sys.exit("Chrome or Edge not found")
    template = (ROOT / "site" / "pdf.html").read_text(encoding="utf-8")
    page = (
        template.replace("{{base}}", (ROOT / "docs").as_uri() + "/")
        .replace("{{guide}}", guide())
        .replace("{{ideas}}", body_of("ideen"))
    )
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        source = pathlib.Path(folder) / "page.html"
        source.write_text(page, encoding="utf-8")
        subprocess.run(
            [browser, "--headless", "--disable-gpu", f"--user-data-dir={folder}/profile", "--no-pdf-header-footer",
             f"--print-to-pdf={ROOT / 'docs' / PDF}", source.as_uri()],
            check=True, timeout=90, capture_output=True,
        )


main()
