"""Build the GitHub Pages site: build_site.py <tag> <folder with release files> <output folder>"""
import base64
import hashlib
import html
import io
import json
import os
import pathlib
import re
import shutil
import sys
import tarfile
import urllib.request

import markdown
from markdown.extensions.toc import slugify_unicode

ROOT = pathlib.Path(__file__).parent.parent
REPOSITORY = os.environ.get("GITHUB_REPOSITORY", "sieferts79-ship-it/leon-display")
DOCS = ("leon-anleitung", "ideen", "technik", "hardware")
PDF = "leon-display.pdf"  # made by tools/build_pdf.py
APP_OFFSET = 0x10000
EWT_URL = "https://registry.npmjs.org/esp-web-tools/-/esp-web-tools-10.5.2.tgz"
EWT_SHA512 = "i5qsHv1bnrb/9gmKEN7qIaDTMOMy6OctrgFVXStrU2s79erY2Z7IKydveNk0eDhQTarfwyR4eXspOUIF6kYawg=="


def fill(template, **values):
    text = (ROOT / "site" / template).read_text(encoding="utf-8")
    return re.sub(r"\{\{(\w+)\}\}", lambda m: values[m[1]], text)


def fix_link(match):
    """Links between the documents stay on the site, all others go to the repository."""
    target = match[1]
    if re.match(r"[a-z]+:|#", target):
        return match[0]
    path, _, anchor = target.partition("#")
    if path.removesuffix(".md") in DOCS:
        path = path.removesuffix(".md") + ".html"
    else:
        file = (ROOT / "docs" / path).resolve()
        if not file.exists():
            sys.exit(f"broken link: {target}")
        path = f"https://github.com/{REPOSITORY}/blob/main/{file.relative_to(ROOT.resolve()).as_posix()}"
    return f'href="{path}{"#" + anchor if anchor else ""}"'


def render(name):
    source = (ROOT / "docs" / f"{name}.md").read_text(encoding="utf-8")
    body = markdown.markdown(
        source,
        extensions=["tables", "sane_lists", "fenced_code", "toc"],
        extension_configs={"toc": {"slugify": slugify_unicode}},
    )
    return source, re.sub(r"<!--.*?-->", "", body, flags=re.S)


def build_docs(out):
    shutil.copytree(ROOT / "docs" / "bilder", out / "bilder", ignore=shutil.ignore_patterns(".*"))
    shutil.copy(ROOT / "docs" / PDF, out)
    for name in DOCS:
        source, body = render(name)
        body = re.sub(r'href="([^"]*)"', fix_link, body)
        body = body.replace("<table>", '<div class="table"><table>').replace("</table>", "</table></div>")
        title = re.search(r"^# (.+)$", source, re.M)[1]
        (out / f"{name}.html").write_text(fill("doc.html", title=html.escape(title), content=body), encoding="utf-8")


def add_firmware(tag, release, out):
    app = (release / "firmware.bin").read_bytes()
    factory = (release / "factory.bin").read_bytes()
    expected = (release / "firmware.bin.sha256").read_text().split()[0]
    if hashlib.sha256(app).hexdigest() != expected:
        sys.exit("firmware.bin does not match its checksum")
    if factory[APP_OFFSET : APP_OFFSET + len(app)] != app or tag.encode() not in app:
        sys.exit("factory.bin does not contain this version")
    name = f"factory-{tag}.bin"  # the version in the name avoids stale copies in caches
    (out / name).write_bytes(factory)
    manifest = {
        "name": "Leon-Display",
        "version": tag,
        "new_install_prompt_erase": False,  # the image overwrites the settings anyway
        "new_install_improv_wait_time": 0,  # WLAN is set up over Bluetooth, not over USB
        "builds": [{"chipFamily": "ESP32", "parts": [{"path": name, "offset": 0}]}],
    }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")


def add_installer(out):
    with urllib.request.urlopen(EWT_URL, timeout=60) as response:
        package = response.read()
    if base64.b64encode(hashlib.sha512(package).digest()).decode() != EWT_SHA512:
        sys.exit("esp-web-tools does not match its checksum")
    target = out / "esp-web-tools"
    target.mkdir()
    with tarfile.open(fileobj=io.BytesIO(package)) as tar:
        for member in tar.getmembers():
            path = pathlib.PurePosixPath(member.name)
            if member.isfile() and (str(path.parent) == "package/dist/web" or str(path) == "package/LICENSE"):
                (target / path.name).write_bytes(tar.extractfile(member).read())


def main():
    tag, release, out = sys.argv[1], pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3])
    out.mkdir(parents=True)
    build_docs(out)
    add_firmware(tag, release, out)
    add_installer(out)
    kind = " (Testversion)" if "-" in tag else ""
    page = fill("index.html", version=tag, kind=kind, repository=REPOSITORY)
    (out / "index.html").write_text(page, encoding="utf-8")
    (out / "style.css").write_bytes((ROOT / "site" / "style.css").read_bytes())


if __name__ == "__main__":
    main()
