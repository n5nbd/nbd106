#!/usr/bin/env python3
from pathlib import Path
import gzip
import sys

# PlatformIO executes this as a SCons extra_script.  It is also intentionally
# runnable directly by install.sh so a newly installed webapp can be embedded
# immediately before the next firmware build.
try:
    Import("env")
    RUNNING_UNDER_SCONS = True
except NameError:
    RUNNING_UNDER_SCONS = False

if RUNNING_UNDER_SCONS:
    ROOT = Path(env.subst("$PROJECT_DIR")).resolve()
else:
    ROOT = Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()

WEBAPP = ROOT / "webapp"
HEADER = ROOT / "include" / "nbd_web_assets.h"
SOURCE = ROOT / "src" / "nbd_web_assets.cpp"

ASSETS = [
    ("INDEX_HTML", WEBAPP / "index.html"),
    ("APP_CSS", WEBAPP / "app.css"),
    ("APP_JS", WEBAPP / "app.js"),
    ("BRAND_ABOUT", WEBAPP / "brand_about.png"),
]

def array_text(data: bytes) -> str:
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        lines.append("  " + ", ".join(f"0x{b:02x}" for b in chunk) + ",")
    return "\n".join(lines)

def write_if_changed(path: Path, text: str) -> bool:
    if path.exists() and path.read_text() == text:
        return False
    path.write_text(text)
    return True

for _, path in ASSETS:
    if not path.is_file():
        raise SystemExit(f"[webapp] ERROR: missing asset: {path}")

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

header_changed = write_if_changed(HEADER, header)
source_changed = write_if_changed(SOURCE, source)

print("[webapp] embedded " + ", ".join(
    f"{symbol.lower()}={len(raw)}->{len(packed)} bytes" for symbol, raw, packed in entries
))

if RUNNING_UNDER_SCONS:
    # nbd_web_assets.cpp is generated during the pre-build script.  PlatformIO/
    # SCons can otherwise reuse the previous object before noticing the generated
    # source changed.  Invalidate this one generated object on every build so the
    # firmware can never contain stale webapp assets.  No other object is touched.
    build_dir = Path(env.subst("$BUILD_DIR")).resolve()
    stale_object = build_dir / "src" / "nbd_web_assets.cpp.o"
    if stale_object.exists():
        stale_object.unlink()
        print(f"[webapp] invalidated stale asset object: {stale_object}")
