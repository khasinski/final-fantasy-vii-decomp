#!/usr/bin/env python3
"""Read FF7 overlay files and the per-version overlay manifest.

Overlay files on the discs are stored three ways:
  - raw (DSCHANGE.X, ENDING.X, MAGIC/*.BIN, MENU/*.MNU);
  - plain gzip (the Interactive Sampler: NARITA/FIELD.BIN, BATTLE/*.BIN);
  - an 8-byte header (decompressed size, a second word) then gzip (the
    Previews disc and retail: FIELD.BIN, BATTLE/*.X).
Builds compare the decompressed image, which is what the game loads.

Manifest (configs/<VERSION>/overlays.txt), one overlay per line:
  <name> <disc path> <vram> [<retail name> <retail disc path>]
"""
from __future__ import annotations

import zlib
from pathlib import Path


def load_overlay(path: Path) -> bytes:
    data = path.read_bytes()
    if data[:2] == b"\x1f\x8b":
        off = 0
    elif data[8:10] == b"\x1f\x8b":
        off = 8
    else:
        return data
    return zlib.decompressobj(31).decompress(data[off:])


def read_manifest(path: Path) -> list[dict]:
    out = []
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        f = line.split()
        e = {"name": f[0], "path": f[1], "vram": int(f[2], 0)}
        if len(f) >= 5:
            e["retail"], e["retail_path"] = f[3], f[4]
        out.append(e)
    return out
