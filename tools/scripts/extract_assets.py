#!/usr/bin/env python3
"""extract_assets.py <version> <module>: textures, models and animations as C initialisers.

They come from the disc and are not part of this repository. configs/<version>/assets.txt lists them,
one `<module> <address> <type> <count> <name>` per line, and the C file that owns one says

    u_long fire_texture[] = {
    #include "magic_fire/fire_texture.inc"
    };
"""

import re
import struct
import sys
from pathlib import Path

FORMAT = {
    "u8": "B",
    "s8": "b",
    "u16": "H",
    "s16": "h",
    "u32": "I",
    "s32": "I",
    "u_long": "I",
}
PER_LINE = {1: 16, 2: 12, 4: 8}


def write_assets(rows, data, base, out, header=0):
    out.mkdir(parents=True, exist_ok=True)
    for _, address, type_, count, name in rows:
        size = struct.calcsize(FORMAT[type_])
        offset = int(address, 16) - base + header
        values = struct.unpack_from(f"<{count}{FORMAT[type_]}", data, offset)
        width = size * 2
        text = [f"0x{value & (1 << 8 * size) - 1:0{width}X}," for value in values]
        step = PER_LINE[size]
        lines = [" ".join(text[i : i + step]) for i in range(0, len(text), step)]
        target = out / f"{name}.inc"
        content = "\n".join(lines) + "\n"
        if not target.exists() or target.read_text() != content:
            target.write_text(content)


if __name__ == "__main__":
    version, module = sys.argv[1:3]
    root = Path(__file__).resolve().parents[2]
    listing = root / f"configs/{version}/assets.txt"
    rows = [line.split("#")[0].split() for line in listing.read_text().splitlines()]
    rows = [row for row in rows if row and row[0] == module]
    if not rows:
        sys.exit()

    if module == "main":
        config, image, header = (
            root / f"configs/{version}/main.yaml",
            root / f"assets/{version}/main.exe",
            0x800,
        )
    else:
        config, image, header = (
            root / f"configs/{version}/overlays/{module}.yaml",
            root / f"original/{version}/overlays/{module}.bin",
            0,
        )
    base = int(re.search(r"vram: (0x\w+)", config.read_text())[1], 16)
    data = image.read_bytes()
    out = root / f"assets/{version}/{module}"
    write_assets(rows, data, base, out, header)
