#!/usr/bin/env python3
"""gen_manual_syms.py <version> <main|overlay> <out.txt>: addresses for the
symbols that only C names.

splat's undefined_syms_auto lists what the split asm uses, so a symbol that only
C refers to is missing there. This writes a PROVIDE() for every undefined symbol
of the module's objects (C, and the split data that points at C statics): address names (D_8009C774, func_80014510) mean
themselves, other names come from the version's symbol files. PROVIDE never
overrides a definition the link already has.

Uninitialised globals (common symbols) get a plain assignment: the original linker
placed them in an order of its own.
"""
import os
import re
import subprocess
import sys
from pathlib import Path

from overlay_io import overlay_sources

ROOT = Path(__file__).resolve().parents[2]


def main() -> int:
    version, module, out = sys.argv[1:4]
    cfg = ROOT / "configs" / version
    folder = Path("src") / version / "main" if module == "main" else overlay_sources(version, module)
    obj = ROOT / "build" / version / folder
    src = ROOT / folder
    known: dict[str, int] = {}
    files = [cfg / "sym.main.txt"]
    if module != "main":
        files += sorted((cfg / "overlays").glob(f"sym.{module}.txt"))
    # names only the C uses (nothing in the split asm refers to them)
    files.append(cfg / "names.main.txt")
    if module != "main":
        files.append(cfg / "overlays" / f"names.{module}.txt")
    for f in files:
        if f.exists():
            for name, addr in re.findall(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+);", f.read_text(), re.M):
                known[name] = int(addr, 16)
    nm = os.environ.get("FF7D_CROSS", "mipsel-linux-gnu-") + "nm"
    objs = [obj / (str(c.relative_to(src)) + ".o") for c in sorted(src.rglob("*.c"))]
    asm = ROOT / "build" / version / "asm" / version / ("main" if module == "main" else f"overlays/{module}")
    objs += sorted(asm.rglob("*.o"))
    if module == "main":  # the files of Sony's library are shared with the releases
        script = (ROOT / "linkers" / version / "main.ld").read_text()
        objs += [ROOT / o for o in sorted(set(re.findall(r"build/\w+/src/retail/[^ ()]*\.c\.o", script)))]
    text = subprocess.run([nm, *map(str, objs)], capture_output=True, text=True, check=True).stdout
    names = set(re.findall(r"^\s+U (\w+)$", text, re.M))
    common = set(re.findall(r"^\w+ [Cc] (\w+)$", text, re.M))
    lines = []
    for n in sorted(names | common):
        m = re.fullmatch(r"(?:D|func)_(8[0-9A-F]{7})(?:_\d+)?", n)
        addr = int(m.group(1), 16) if m else known.get(n)
        if addr is not None:
            lines.append(f"{n} = 0x{addr:08X};\n" if n in common else f"PROVIDE({n} = 0x{addr:08X});\n")
    text = "".join(lines)
    path = Path(out)
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
