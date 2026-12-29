"""coverage.py [--check]: count what of the game is C, and write docs/coverage.md.

Reads what `make verify-all` and `make verify-retail` leave in build/, so run them first. Nothing is estimated: every
byte of the files is in one column. --check only compares docs/coverage.md with the count.
"""

import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile

from retail import BOOT, address_map

PAGE = Path("docs/coverage.md")
DEMOS = ("SAMPLER", "PREVIEWS")
# C functions that name registers or have assembly of their own, see docs/submar-exceptions.md and
# docs/remaining-workarounds.md.
EXCEPTIONS = {
    "KawaiSetColorToPartPktsBelowLvl",
    "KawaiGradientColor",
    "SubDrawSeaFloor",
    "SubDrawColumns",
    "SubDrawMines",
    "SubAimEnemies",
    "SubAimTorpedoes",
    "SubRotPlayer",
    "SubSeaSplit",
}
MAP_ROW = re.compile(r"^ (\.\w+)\s+0x[0-9a-f]+\s+0x([0-9a-f]+) (\S+\.o)$", re.M)


def is_sdk(source):
    return "psxsdk" in source


def demo_code(version):
    """Bytes of code by kind, from the linker maps of the demo."""
    folder = Path("build") / version
    count = Counter()
    for path in [folder / "main.map", *sorted(folder.glob("overlays/*/*.map"))]:
        text = path.read_text().split("Linker script and memory map", 1)[1]
        for section, size, name in MAP_ROW.findall(text):
            if section != ".text":
                continue
            if name.startswith(f"build/{version}/asm/"):
                assert is_sdk(name) or not int(size, 16), name
                kind = "sdk_asm"
            elif name.endswith(".s.o"):
                kind = "asm"
            else:
                kind = "sdk" if is_sdk(name) else "c"
            count[kind] += int(size, 16)
        with path.with_suffix(".elf").open("rb") as f:
            symbols = ELFFile(f).get_section_by_name(".symtab").iter_symbols()
            sizes = {s.name: s["st_size"] for s in symbols if s.name in EXCEPTIONS and s["st_size"]}
            count["exceptions"] += sum(sizes.values())
    return count


def split_gaps(covered, data):
    """The bytes that no source covers, each piece with whether there is code in front of it."""
    end = 0
    after_code = False
    for start, stop, is_code in [*sorted(covered), (len(data), len(data), False)]:
        assert start >= end, "two sources for the same bytes"
        if start > end:
            yield data[end:start], after_code
        end = stop
        after_code = is_code


def exceptions(version, row):
    """Bytes of the functions of EXCEPTIONS in a row of matches."""
    # The first Japanese release has another SubRotPlayer, which is plain C.
    names = EXCEPTIONS - {"SubRotPlayer"} if version == "JP" else EXCEPTIONS
    if "symbols" in row:
        return sum(row["symbols"][name][1] for name in names & row["symbols"].keys())
    return row["bytes"] if row.get("function") in names else 0


def retail_bytes(version):
    """Every byte of the executable and the modules by kind, from the results of verify."""
    folder = Path("build") / version
    report = json.loads((folder / "matched.json").read_text())
    disc = json.loads((folder / "disc.json").read_text())
    if report["map_sha256"] != hashlib.sha256(address_map(version).read_bytes()).hexdigest():
        sys.exit(f"{version}: run verify again, the address map is newer")
    count = Counter()
    covered = defaultdict(list)
    for key in ("matches", "assembly", "data", "assets", "buffers", "alignment"):
        for row in report[key]:
            sdk = is_sdk(row.get("source", ""))
            kind = {"matches": "sdk" if sdk else "c", "assembly": "asm", "data": "sdk_data" if sdk else "data"}
            count[kind.get(key, key)] += row["bytes"]
            start = int(row["offset"], 16)
            covered[row["module"]].append((start, start + row["bytes"], key in ("matches", "assembly")))
            if key == "matches":
                count["exceptions"] += exceptions(version, row)
    for module, info in disc["modules"].items():
        data = Path(info["path"]).read_bytes()
        count["size"] += len(data)
        for gap, after_code in split_gaps(covered[module], data):
            if module == "main" and after_code and any(gap):
                count["sdk_asm"] += len(gap)
            else:
                used = len(gap.rstrip(b"\0"))
                count["other"] += used
                count["zeros"] += len(gap) - used
    kinds = set(count) - {"size", "exceptions"}
    assert sum(count[kind] for kind in kinds) == count["size"], version
    return count


def table(names, rows):
    lines = ["| " + " | ".join(names) + " |", "|---|" + "---:|" * (len(names) - 1)]
    lines += ["| " + " | ".join(f"{v:,}" if isinstance(v, int) else v for v in row) + " |" for row in rows]
    return "\n".join(lines)


def page(counts):
    total = sum(counts.values(), Counter())
    game = total["c"] + total["asm"]
    plain_bytes = total["c"] - total["exceptions"]
    code = []
    for version, n in counts.items():
        share = n["c"] / (n["c"] + n["asm"])
        plain = (n["c"] - n["exceptions"]) / (n["c"] + n["asm"])
        code.append((f"`{version}`", n["c"], n["exceptions"], n["asm"], f"{share:.2%}", f"{plain:.2%}", n["sdk"], n["sdk_asm"]))
    kinds = ("size", "data", "sdk_data", "assets", "buffers", "zeros", "alignment", "other")
    files = [
        (f"`{version}`", n["size"], n["c"] + n["asm"] + n["sdk"] + n["sdk_asm"], *(n[kind] for kind in kinds[1:]))
        for version, n in counts.items()
        if version not in DEMOS
    ]
    code_names = ("Version", "Game, C", "with exceptions", "Game, assembly", "C", "C without exceptions", "Sony, C", "Sony, from the disc")
    file_names = ("Version", "All files", "Code", "Game data", "Sony data", "Disc contents", "Buffers", "Zeros", "Alignment", "Other")
    return f"""# Coverage

Written by `make coverage` from the results of `make verify-all` and `make verify-retail`. All sizes are in bytes.

The game executable and every unpacked code overlay match byte for byte in both demos and all eight retail
builds. We count each retail release once, using [Disc 1 as the reference](disc-wishlist.md#retail-discs).
The comparison excludes movies, sound, field maps, text and other disc assets.
Two later programs are tracked separately and excluded from these totals.
[Super Nova on Disc 3](cross-disc.md) matches all 43,376 code bytes on each of three releases.
[Perfect Guide on Disc 4](perfect-guide.md) is a partial build.

## Code

Across these builds, C accounts for **{total["c"]:,} of {game:,} game code bytes ({total["c"] / game:.2%})**.
Assembly accounts for {total["asm"]:,} bytes. Excluding the entire C functions with exceptions
leaves {plain_bytes / game:.2%} in plain C, a gap of {game - plain_bytes:,} bytes. The SDK separately uses
{total["sdk_asm"]:,} bytes of code from the discs.

These totals count linked copies. The same [model renderer](../src/common/field/field_model_draw.s)
appears in FIELD, WORLD, CHOCOBO and HIGHWAY in each retail build. A single source change can
therefore affect several rows and several modules per row.

{table(code_names, code)}

- **Game, C**: functions of Square's code that are compiled from C.
- **with exceptions**: how much of it is in functions that name registers or have assembly of their own. There are
  {len(EXCEPTIONS)}, two in the field module and seven in the submarine battle, see
  [submar-exceptions.md](submar-exceptions.md) and [remaining-workarounds.md](remaining-workarounds.md). The whole
  function counts, also when it is about one instruction.
- **Game, assembly**: the `.s` files of `src/`. Most were certainly written in assembly, the field model functions are
  compiler output that was changed by hand.
- **C** and **C without exceptions**: the share in the code of the game, C and assembly together. Sony's library is in
  neither part of these fractions.
- **Sony, C**: functions of the PsyQ library that are compiled from C, see [sdk-sources.md](sdk-sources.md).
- **Sony, from the disc**: the rest of the library. It is not in the repository, the build takes it from the disc. In
  the releases and in `PREVIEWS` that is Sony's assembly; in `SAMPLER` also C of older versions.

So the code of the game is complete, in the sense that all of it has a source here, but not all of it is C.

## Files of the releases

{table(file_names, files)}

- **Code** is the sum of the code above. Each other byte is in exactly one of the columns behind it.
- **Game data**, **Sony data**: tables and variables with a value, written in C.
- **Disc contents**: textures, models, animations and the like. They are not in the repository: the C has the type and
  the place, the build extracts the contents. They match by definition and prove nothing.
- **Buffers**: zeros behind a picture in a larger array.
- **Zeros**: variables without a value.
- **Alignment**: padding, some of it with garbage of Sony's assembler.
- **Other**: the header of the executable (2,048 bytes), strings of Sony's library, the jump tables of the shared battle
  effects, which are compiled and compared but not counted, and a few bytes of garbage at the end of files.
"""


def main():
    counts = {version: demo_code(version) for version in DEMOS}
    counts |= {version: retail_bytes(version) for version in BOOT}
    text = page(counts)
    if sys.argv[1:] == ["--check"]:
        return 0 if PAGE.read_text() == text else f"{PAGE} is out of date, run make coverage"
    PAGE.write_text(text)
    print(f"Updated {PAGE}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
