#!/usr/bin/env python3
from pathlib import Path
import gzip

Import("env")

ROOT = Path(env.subst("$PROJECT_DIR")).resolve()
WEBAPP = ROOT / "webapp"
HEADER = ROOT / "include" / "nbd_web_assets.h"
SOURCE = ROOT / "src" / "nbd_web_assets.cpp"

ASSETS = [
    ("INDEX_HTML", WEBAPP / "index.html"),
    ("APP_CSS", WEBAPP / "app.css"),
    ("APP_JS", WEBAPP / "app.js"),
]

def array_text(data: bytes) -> str:
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        lines.append("  " + ", ".join(f"0x{b:02x}" for b in chunk) + ",")
    return "\n".join(lines)

def write_if_changed(path: Path, text: str):
    if path.exists() and path.read_text() == text:
        return
    path.write_text(text)

entries = []
for symbol, path in ASSETS:
    raw = path.read_bytes()
    packed = gzip.compress(raw, compresslevel=9, mtime=0)
    entries.append((symbol, raw, packed))

header = '''#pragma once
#include <Arduino.h>
#include <cstddef>
#include <cstdint>

namespace nbd { namespace web_assets {
'''
for symbol, raw, packed in entries:
    header += f"extern const uint8_t {symbol}_GZ[] PROGMEM;\n"
    header += f"extern const size_t {symbol}_GZ_LEN;\n"
header += "} }\n"

source = '''// GENERATED FILE. Edit webapp/*, not this file.
#include "nbd_web_assets.h"

namespace nbd { namespace web_assets {
'''
for symbol, raw, packed in entries:
    source += f"\nconst uint8_t {symbol}_GZ[] PROGMEM = {{\n{array_text(packed)}\n}};\n"
    source += f"const size_t {symbol}_GZ_LEN = sizeof({symbol}_GZ);\n"
source += "\n} }\n"

write_if_changed(HEADER, header)
write_if_changed(SOURCE, source)
print("[webapp] embedded " + ", ".join(
    f"{symbol.lower()}={len(raw)}->{len(packed)} bytes" for symbol, raw, packed in entries
))
