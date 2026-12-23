"""Compress web/index.html and embed it into the firmware as a byte array."""
import gzip
import pathlib

Import("env")  # noqa: F821 - provided by PlatformIO

source = pathlib.Path(env.subst("$PROJECT_DIR")) / "web" / "index.html"  # noqa: F821
target_dir = pathlib.Path(env.subst("$BUILD_DIR")) / "generated"  # noqa: F821
target = target_dir / "index_html.h"

data = gzip.compress(source.read_bytes(), 9, mtime=0)
rows = (", ".join(str(b) for b in data[i : i + 24]) for i in range(0, len(data), 24))
text = (
    "#pragma once\n#include <stdint.h>\n// Generated from web/index.html, gzip\n"
    "constexpr uint8_t kIndexHtml[] = {\n" + ",\n".join(rows) + "};\n"
)
target_dir.mkdir(parents=True, exist_ok=True)
if not target.exists() or target.read_text() != text:
    target.write_text(text)
print(f"Web page: {len(data)} bytes compressed")
env.Append(CPPPATH=[str(target_dir)])  # noqa: F821
