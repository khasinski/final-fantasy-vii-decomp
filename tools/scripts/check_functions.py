#!/usr/bin/env python3
"""check_functions.py <src/V/.../file.c> [function ...]: compile one C file and
compare every function with the demo's bytes, relocated words by their symbol.

Quicker than a link and says which functions differ; `make overlay-check` /
`make check` stays the final word (data, rodata and jump tables).
-d prints the first differing instructions of each function.
"""
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from overlay_io import overlay_sources

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[2]
MASK = {4: 0x03FFFFFF, 5: 0xFFFF, 6: 0xFFFF, 7: 0xFFFF, 2: 0xFFFFFFFF, 10: 0xFFFF}


def symbols(version: str, module: str) -> dict[str, int]:
    cfg = ROOT / "configs" / version
    files = [*cfg.glob("sym.*.txt"), *cfg.glob("names.*.txt"), *cfg.glob("undefined*.txt")]
    if module != "main":
        files += [*(cfg / "overlays").glob(f"*.{module}.*txt")]
    out: dict[str, int] = {}
    for f in files:
        for n, a in re.findall(r"^(\w+)\s*=\s*(0x[0-9A-Fa-f]+);", f.read_text(), re.M):
            out[n] = int(a, 16)
    return out


def main() -> int:
    args = [a for a in sys.argv[1:] if a != "-d"]
    detail = "-d" in sys.argv
    src = Path(args[0]).resolve().relative_to(ROOT)
    only = set(args[1:])
    version = "PREVIEWS" if src.parts[1] == "common" else src.parts[1]
    if src.parts[2] == "main":
        module = "main"
        folder = Path("src") / version / module
    else:
        module = src.parts[2] if src.parts[1] == "common" else src.parts[3]
        folder = overlay_sources(version, module)
    rel = str(src.relative_to(folder).with_suffix(""))
    cfg = ROOT / "configs" / version / ("main.yaml" if module == "main" else f"overlays/{module}.yaml")
    text = cfg.read_text()
    vram = int(re.search(r"vram: (0x\w+)", text)[1], 16)
    start = 0x800 if module == "main" else 0
    subs = re.findall(r"- \[(0x\w+), (\S+?)(?:, ([\w/]+))?\]", text)
    offs = [int(a, 16) for a, _, _ in subs] + [int(x, 16) for x in re.findall(r"- \[(0x\w+)\]", text)]
    at = next(int(a, 16) for a, k, n in subs if k == "c" and n == rel)
    end = min(o for o in offs if o > at)
    target = ROOT / (f"assets/{version}/main.exe" if module == "main" else f"original/{version}/overlays/{module}.bin")
    want = target.read_bytes()[at:end]
    base = vram + at - start
    with tempfile.TemporaryDirectory() as tmp:
        obj = Path(tmp) / "o.o"
        r = subprocess.run([str(ROOT / "tools/scripts/cc.sh"), str(src), str(obj)], cwd=ROOT, capture_output=True,
                           env=dict(os.environ, FF7D_VERSION=version))
        if r.returncode or not obj.exists():
            err = r.stderr.decode(errors="replace").splitlines()
            print("compile failed (old cc1 often prints no useful message):")
            print("\n".join([x for x in err if "Warning" not in x and "warning" not in x][:15]))
            inc = [f"-I{ROOT}/include/{version}", f"-I{ROOT}/include", f"-I{ROOT}/include/psxsdk", f"-I{ROOT}/assets/{version}"]
            c = subprocess.run(["clang", "-fsyntax-only", "-target", "mipsel-linux-gnu", "-w", "-nostdinc", "-DFF7_STR",
                                "-Wno-implicit-function-declaration", "-Wno-implicit-int", "-Wno-return-mismatch",
                                "-Wno-int-conversion", "-Wno-incompatible-pointer-types", *inc, str(src)],
                               cwd=ROOT, capture_output=True, text=True, errors="replace")
            print("clang's opinion:\n" + "\n".join(x for x in c.stderr.splitlines() if "error:" in x)[:3000])
            return 1
        with obj.open("rb") as f:
            elf = ELFFile(f)
            names = [s.name for s in elf.iter_sections()]
            tx = names.index(".text")
            data = elf.get_section(tx).data()
            st = elf.get_section_by_name(".symtab")
            funcs = sorted({(s["st_value"], s.name) for s in st.iter_symbols()
                            if s["st_shndx"] == tx and s["st_info"]["type"] in ("STT_FUNC", "STT_NOTYPE", "STT_OBJECT")
                            and re.fullmatch(r"[A-Za-z]\w*", s.name) and not re.match(r"LM\d|LBB|LBE|LC\d|gcc2", s.name)})
            rels = {}
            sec = elf.get_section_by_name(".rel.text")
            for x in sec.iter_relocations() if sec else []:
                s = st.get_symbol(x["r_info_sym"])
                rels[x["r_offset"]] = (x["r_info_type"], s.name, s["st_shndx"], s["st_value"])
    known = symbols(version, module)

    def address(name: str):
        m = re.fullmatch(r"(?:D|func|jtbl)_(8[0-9A-F]{7})(?:_\d+)?", name)
        return int(m[1], 16) if m else known.get(name)

    seen: dict[int, str] = {}
    for v, n in funcs:
        seen.setdefault(v, n)
    order = sorted(seen)
    bad = 0
    shift = 0
    for i, v in enumerate(order):
        size = (order[i + 1] if i + 1 < len(order) else len(data)) - v
        name = seen[v]
        # where the demo has it: the symbol file knows, else follow the layout
        a = address(name)
        o = a - base if a is not None and base <= a < base + len(want) else v + shift
        shift = o - v
        nxt = None
        if i + 1 < len(order):
            b = address(seen[order[i + 1]])
            nxt = b - base if b is not None and base <= b < base + len(want) else None
        diffs = []
        for k in range(0, size, 4):
            w = struct.unpack_from("<I", data, v + k)[0]
            t = struct.unpack_from("<I", want, o + k)[0] if o + k + 4 <= len(want) else None
            if t is None:
                diffs.append((k, w, 0, "past the end"))
                continue
            note = ""
            if v + k in rels:
                kind, sym, shn, val = rels[v + k]
                m = MASK.get(kind, 0)
                if (w & ~m) != (t & ~m):
                    diffs.append((k, w, t, sym))
                elif kind == 4:
                    there = 0x80000000 | (t & 0x3FFFFFF) << 2
                    if shn == tx:
                        inner = val + ((w & 0x3FFFFFF) << 2)
                        a = address(seen[inner]) if inner in seen else None
                    else:
                        a = address(sym)
                    if a is not None and a != there:
                        diffs.append((k, w, t, f"calls {sym or seen.get(inner)}, demo calls 0x{there:08X}"))
            elif w != t:
                note = ""
                if (w >> 26) in (2,) and (t >> 26) == 2:
                    continue
                diffs.append((k, w, t, note))
        if nxt is not None and nxt - o != size:
            diffs.append((size, 0, 0, f"size {size // 4} words, the demo's is {(nxt - o) // 4}"))
        if diffs:
            bad += 1
            if not only or name in only:
                print(f"DIFF {name} (0x{base + o:08X}): {len(diffs)} of {size // 4} words, first at +0x{diffs[0][0]:X}"
                      + (f"; {diffs[-1][3]}" if diffs[-1][3] else ""))
                if detail:
                    show(diffs[:12])
    print(f"{src}: {len(order) - bad} of {len(order)} functions match")
    return bad != 0


def show(diffs) -> None:
    from rabbitizer import Instruction

    for k, w, t, note in diffs:
        print(f"    +{k:04X}  {Instruction(w).disassemble():<38} | demo {Instruction(t).disassemble():<38} {note}")


if __name__ == "__main__":
    sys.exit(main())
