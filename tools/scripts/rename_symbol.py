#!/usr/bin/env python3
"""rename_symbol.py <version> <old> <new> [<old> <new> ...]: rename functions or
variables in the C, the headers and the symbol files of one version.

An address name (func_800A1234, D_80062D98) that gets a real name is added to
the symbol file of the module it lives in, so the next split uses it too.
A symbol the split asm has no label for (a field of a bigger object) goes to
the module's names file, which only the linker reads.
Options: --overlay <name> says which overlay an address above 0x800A0000 is in
(needed when several overlays share the address).
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OVERLAY_BASE = 0x800A0000


def main() -> int:
    args = sys.argv[1:]
    overlay = None
    if "--overlay" in args:
        i = args.index("--overlay")
        overlay = args[i + 1]
        del args[i:i + 2]
    version, pairs = args[0], list(zip(args[1::2], args[2::2]))
    if not pairs or len(args) % 2 == 0:
        sys.exit(__doc__)
    cfg = ROOT / "configs" / version
    shared = [p for d in (ROOT / "include" / version, ROOT / "src" / version) for p in d.rglob("*.[ch]")]
    if overlay:
        shared = [p for p in shared if "overlays" not in p.parts or overlay in p.parts]
    config = [p for p in cfg.rglob("*.txt") if re.match(r"(sym|names)\.", p.name) or p.name.startswith("undefined")]
    if overlay:
        config = [p for p in config if "overlays" not in p.parts or p.name.split(".")[1] == overlay]
    texts = {p: p.read_text(errors="surrogateescape") for p in shared + config}
    before = dict(texts)
    for old, new in pairs:
        if not re.fullmatch(r"[A-Za-z_]\w*", new):
            sys.exit(f"bad name {new}")
        taken = re.compile(rf"\b{new}\b")
        clash = [str(p.relative_to(ROOT)) for p, t in texts.items() if taken.search(t)]
        if clash:
            print(f"{new}: already used in {', '.join(clash[:4])}; {old} left alone", file=sys.stderr)
            continue
        word = re.compile(rf"\b{old}\b")
        for p in texts:
            texts[p] = word.sub(new, texts[p])
        if any(re.search(rf"^{new}\s*=", texts[p], re.M) for p in config):
            continue
        m = re.fullmatch(r"(func|D|jtbl)_(8[0-9A-F]{7})", old)
        if not m:
            continue
        addr = int(m.group(2), 16)
        func = m.group(1) == "func"
        module = "main" if addr < OVERLAY_BASE else overlay
        if module is None:
            users = {p.parts[p.parts.index("overlays") + 1] for p, t in texts.items()
                     if "overlays" in p.parts and p.suffix == ".c" and re.search(rf"\b{new}\b", t)}
            for u in sorted(users):
                y = cfg / "overlays" / f"{u}.yaml"
                vram = int(re.search(r"vram: (0x\w+)", y.read_text())[1], 16)
                size = int(re.findall(r"^ *- \[(0x[0-9A-Fa-f]+)\]", y.read_text(), re.M)[-1], 16)
                if vram <= addr < vram + size:
                    module = u
            if module is None:
                if len(users) != 1:
                    sys.exit(f"{old}: use --overlay (users: {sorted(users)})")
                module = users.pop()
        asm = ROOT / "asm" / version / ("main" if module == "main" else f"overlays/{module}")
        labelled = subprocess.run(["grep", "-rqE", rf"^(glabel|dlabel|jlabel|alabel) {old}\b", str(asm)]).returncode == 0
        kind = "sym" if labelled else "names"
        path = cfg / f"{kind}.main.txt" if module == "main" else cfg / "overlays" / f"{kind}.{module}.txt"
        text = texts.get(path, path.read_text() if path.exists() else "")
        if text and not text.endswith("\n"):
            text += "\n"
        texts[path] = text + f"{new} = 0x{addr:08X};" + (" // type:func" if func and labelled else "") + "\n"
    n = 0
    for p, t in texts.items():
        if before.get(p) != t:
            p.write_text(t, errors="surrogateescape")
            n += 1
    print(f"{n} files changed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
