"""Print the CHANGELOG.md section for a tag. Pre-releases use the unreleased section."""
import pathlib
import re
import sys

tag = sys.argv[1]
text = pathlib.Path(__file__).parent.parent.joinpath("CHANGELOG.md").read_text(encoding="utf-8")
sections = {m[1].strip(): m[2].strip() for m in re.finditer(r"^## (.+?)\n(.*?)(?=^## |\Z)", text, re.M | re.S)}
for title, body in sections.items():
    if title.split(" ")[0] == tag:
        print(body)
        break
else:
    if "-" not in tag:
        sys.exit(f"CHANGELOG.md has no section for {tag}")
    print(sections.get("Unveröffentlicht", ""))
