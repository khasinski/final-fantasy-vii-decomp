#!/usr/bin/env python3
"""Extract overlays and write their splat configs from the manifest.

For every line of configs/<VERSION>/overlays.txt:
  - original/<VERSION>/overlays/<name>.bin  the decompressed overlay image;
  - configs/<VERSION>/overlays/<name>.yaml   splat config (kept if present,
    unless --force), with a first-guess layout: rodata before the first
    function, one C file of text, data after the last return;
  - configs/<VERSION>/overlays/sym.<name>.txt  hand-curated names (created
    empty), 

The text guess: the start is the lowest of the first `addiu $sp,$sp,-n` and
the lowest jal target inside the overlay; the end follows the last `jr $ra`
whose delay slot is a nop or a stack release.

Usage: gen_overlay_configs.py VERSION [--force] [--only NAME...]
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from overlay_io import load_overlay, overlay_sources, read_manifest  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]


def text_range(data: bytes, vram: int) -> tuple[int, int]:
    n = len(data) // 4
    w = struct.unpack_from(f"<{n}I", data)
    prologues = [i for i, x in enumerate(w) if x >> 16 == 0x27BD and x & 0x8000]
    if not prologues:
        return 0, 0
    targets = []
    for x in w:
        if x >> 26 == 3:
            t = ((x & 0x03FFFFFF) << 2) | 0x80000000
            if vram <= t < vram + len(data) and (t - vram) // 4 <= prologues[-1]:
                targets.append((t - vram) // 4)
    start = min([prologues[0]] + targets)
    end = None
    for i in range(n - 2, start, -1):
        nxt = w[i + 1]
        if w[i] == 0x03E00008 and (nxt == 0 or (nxt >> 16 == 0x27BD and not nxt & 0x8000)):
            end = i + 2
            break
    if end is None:
        return 0, 0
    return start * 4, end * 4


def main_gp(version: str) -> str:
    cfg = (ROOT / f"configs/{version}/main.yaml").read_text()
    return re.search(r"gp_value: (\S+)", cfg).group(1)


def config_text(version: str, e: dict, data: bytes, start: int, end: int) -> str:
    name, vram = e["name"], e["vram"]
    sha = hashlib.sha1(data).hexdigest()
    subs = []
    if end == 0:  # no code found: data only
        subs.append(f"      - [0x0, data, {name}]")
    elif start > 0:
        subs.append(f"      - [0x0, rodata, {name}]")
    if end:
        subs.append(f"      - [0x{start:X}, c, {name}]")
    if end and end < len(data):
        subs.append(f"      - [0x{end:X}, data, {name}]")
    retail = f"\n# Retail counterpart: {e['retail']} ({e['retail_path']})" if "retail" in e else ""
    return f"""name: {name} ({e['path']}) - Final Fantasy VII (USA) {version}
sha1: {sha}
options:
  basename: {name}
  target_path: original/{version}/overlays/{name}.bin
  base_path: ../../..
  platform: psx
  compiler: GCC

  asm_path: asm/{version}/overlays/{name}
  src_path: {overlay_sources(version, name)}
  build_path: build/{version}

  ld_script_path: linkers/{version}/overlays/{name}.ld
  ld_wildcard_sections: True

  migrate_rodata_to_functions: False
  # Write asm for every function, also the ones in C (diffs).
  disassemble_all: True
  find_file_boundaries: True

  # Overlays share main's $gp.
  gp_value: {main_gp(version)}

  o_as_suffix: False
  use_legacy_include_asm: False

  asm_function_macro: glabel
  asm_jtbl_label_macro: jlabel
  asm_data_macro: dlabel
  generate_asm_macros_files: False

  section_order: [".rodata", ".text", ".data", ".sdata", ".sbss", ".bss"]

  symbol_addrs_path:
    - configs/{version}/sym.main.txt
    - configs/{version}/overlays/sym.{name}.txt

  undefined_funcs_auto_path: linkers/{version}/overlays/undefined_funcs_auto.{name}.txt
  undefined_syms_auto_path: linkers/{version}/overlays/undefined_syms_auto.{name}.txt

  subalign: 4

  string_encoding: ASCII
  data_string_encoding: ASCII
  rodata_string_guesser_level: 2
  data_string_guesser_level: 2

  ld_bss_is_noload: True
{retail}
# Loaded at 0x{vram:08X}; {len(data):#x} bytes decompressed. Layout is a first
# guess (tools/scripts/gen_overlay_configs.py): text 0x{start:X}..0x{end:X}.
segments:
  - name: {name}
    type: code
    start: 0x0
    vram: 0x{vram:08X}
    align: 4
    subalign: 4
    subsegments:
{chr(10).join(subs)}

  - [0x{len(data):X}]
"""


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("version")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--only", nargs="*")
    args = ap.parse_args()

    v = args.version
    cfg_dir = ROOT / f"configs/{v}/overlays"
    orig_dir = ROOT / f"original/{v}/overlays"
    cfg_dir.mkdir(parents=True, exist_ok=True)
    orig_dir.mkdir(parents=True, exist_ok=True)
    for e in read_manifest(ROOT / f"configs/{v}/overlays.txt"):
        if args.only and e["name"] not in args.only:
            continue
        data = load_overlay(ROOT / f"disc/extracted/{v}/{e['path']}")
        (orig_dir / f"{e['name']}.bin").write_bytes(data)
        for sym in (cfg_dir / f"sym.{e['name']}.txt",):
            if not sym.exists():
                sym.write_text("")
        cfg = cfg_dir / f"{e['name']}.yaml"
        start, end = text_range(data, e["vram"])
        status = "kept"
        if args.force or not cfg.exists():
            cfg.write_text(config_text(v, e, data, start, end))
            status = "written"
        print(f"{e['name']:16} {len(data):#8x}  text {start:#7x}..{end:#7x}  {status}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
