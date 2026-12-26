#!/usr/bin/env python3
"""magic_assets.py <map folder> [--write]: list the textures, models and unit files of the battle effects.

The rows of configs/retail/assets.txt for MAGIC come from this script. It reads <map folder>/<VERSION>.json,
the maps that `discover` writes, and the overlays in original/. An asset is recognized by its own header in
the part of an overlay that no matched code or data covers. Its name is the variable that the code uses.
Shapes of a model have no header: they go from their variable to the next known thing.
"""

import json
import re
import struct
import sys
from collections import Counter
from functools import cache
from pathlib import Path

from extract_assets import SIZES, layout_of, place_assets
from retail_match import map_symbols

VERSIONS = ("USA", "PAL", "PAL_FR", "PAL_DE", "PAL_ES", "JP_INT", "JP")
ASSET_LIST = Path("configs/retail/assets.txt")
DATA_LIST = Path("configs/retail/data.txt")
BEGIN = "# Battle effects, written by tools/scripts/magic_assets.py"
# Type of the C variable and the start of its definition. A shape is a list of vertices.
TYPES = {
    "pages": ("u_long", "u_long"),
    "tim": ("u_long", "u_long"),
    "model": ("s32", "s32"),
    "unit": ("s32", "s32"),
    "shape": ("s16*4", "SVECTOR"),
    "animation": ("u8", "u8"),
}
# Models that matched code does not name, called after what they show, by the name they would get without this.
# "Unused" stays where no matched code reads them. The comments say how the content is known.
RECOGNIZED = {
    "g_BlasterUnusedModel1": "g_BlasterUnusedGlowDiscModel",  # flat, bright in the middle, black at the edge
    "g_Bushin2UnusedModel1": "g_Bushin2UnusedRingModel",  # flat with a hole, white inside, black outside
    "g_EnergyUnusedModel1": "g_EnergyUnusedBallModel",  # the vertices of g_HoDenBallModel
    "g_EraveUnusedModel1": "g_EraveUnusedRimModel",  # a ring of ground, raised between its two edges
    "g_Geki2UnusedModel1": "g_Geki2UnusedCylinderModel",  # open, as wide as the domes
    "g_HadoUnusedModel1": "g_HadoUnusedBallModel",  # the same bytes as in energy
    "g_KnightsUnusedModel1": "g_KnightsUnusedSquareAModel",  # flat, four by four faces with a picture
    "g_KnightsUnusedModel2": "g_KnightsUnusedSquareBModel",  # the same with another picture
    "g_LamuUnusedModel1": "g_LamuUnusedStoneModel",  # the picture and palette of g_LamuStoneModel
    "g_NapalmUnusedModel3": "g_NapalmUnusedBurstModel",  # the vertices of g_BlasterBurstModel
    "g_NorthernUnusedModel1": "g_NorthernUnusedGlowDiscModel",
    "g_QuasarUnusedModel1": "g_QuasarUnusedGlowDiscModel",
    "g_RivaUnusedShape1": "g_RivaUnusedTidalRestShape",  # the vertices of g_RivaTidalWaveModel itself
    "g_SivaUnusedModel1": "g_SivaUnusedIceShardModel",  # the faces, picture and palette of g_SivaIceShardModel
    "g_SlowUnusedShape1": "g_SlowUnusedClosedShape",  # the vertices of g_MagicClosedClock
    "g_SouthernUnusedModel1": "g_SouthernUnusedGlowDiscModel",  # the same bytes as in northern
    "g_TifaUnusedModel1": "g_TifaUnusedGlareModel",  # the same bytes as g_Odin1GlareModel
    "g_TitanUnusedModel1": "g_TitanUnusedRockModel",  # the picture of g_TitanRockModel, the faces of other rocks
}
# Pictures that lie at the start of a larger buffer, with its size: the code loads other files over them,
# in antlion it builds the mesh of the pit there. The rest is zero on the disc.
WIDTHS = {"u_long": 4, "s32": 4, "SVECTOR": 8, "u8": 1}
BUFFERS = {
    ("magic_antlion", "g_MagicTimData"): 0x30120,
    ("magic_knights", "g_MagicKnightFileA"): 0x20800,
    ("magic_odin1", "g_MagicTim"): 0x20400,
    ("magic_vahamut", "g_MagicTexture"): 0x20400,
    ("magic_vahamut0", "g_MagicFile"): 0x20800,
    ("magic_vahamut2", "g_MagicTextures"): 0x10400,
}
# What the code calls the start of an asset that is more than that: the first word of a model, which it reads as a
# variable, and the memory of a picture that it reuses once the picture is in the VRAM. The asset has the other name.
PARTS = {"g_MagicIceSize", "g_MagicPages"}
SHAPE = re.compile(r"Vert|Shape|Ground(From|To)|Terrain|Beam(Thin|Wide)|Wave(From|To)$")
ANIMATION = re.compile(r"Anim$")


def measure(kind, data, at):
    """Size of the thing at an offset if it is one of this kind, or 0."""
    try:
        size = SIZES[kind](data, at)
    except (ValueError, struct.error):
        return 0
    return size if at + size <= len(data) else 0


class Overlay:
    """What a map knows about an effect: covered ranges, and the names that code and data use."""

    def __init__(self, module, plan, data, origin):
        self.data = data
        self.origin = origin
        self.taken = []
        self.code = {}  # name -> offset, from matched code
        self.pointers = {}  # name -> offset, from matched data
        self.stops = set()
        for source, unit in plan["units"].items():
            if Path(source).parent.name == module:
                for group in unit.get("groups", [unit]):
                    spans = group.get("functions", {"": (0, group.get("size", 0))}).values()
                    self.add_code(group["addresses"], spans)
        for unit in plan["effects"].get(module, {}).values():
            self.add_code(unit["addresses"], [(0, unit["size"])])
        for source, groups in plan["data"].items():
            if Path(source).parent.name != module:
                continue
            for group in groups:
                base = int(group["address"], 16) - origin
                self.taken += [(base + at, base + at + size) for at, size in group["objects"]]
                for name, value in group["symbols"].items():
                    self.add_name(self.pointers, name, value)
        self.taken.sort()

    def add_code(self, addresses, spans):
        base = int(addresses[".text"], 16) - self.origin
        self.taken += [(base + at, base + at + size) for at, size in spans]
        for name, value in addresses.items():
            self.add_name(self.code, name, value)

    def add_name(self, names, name, value):
        offset = int(value, 16) - self.origin
        if not 0 <= offset < len(self.data):
            return
        self.stops.add(offset)
        if name[0] != "." and names.setdefault(name, offset) != offset:
            raise ValueError(f"{name} has two addresses")

    def free(self, start, end):
        return end <= len(self.data) and not any(a < end and b > start for a, b in self.taken)

    def names(self, offset):
        """Names at an offset, those of the code first: a map tells their address."""
        tables = (self.code, self.pointers)
        return list(dict.fromkeys(n for t in tables for n in sorted(t) if t[n] == offset))


def find_assets(overlay):
    """Yield (offset, size, kind, whether the header tells the size) in order."""
    data = overlay.data
    end = len(data.rstrip(b"\0"))
    found = []

    def claim(at, size, kind, sized):
        found.append((at, size, kind, sized))
        overlay.taken.append((at, at + size))

    def next_thing(at):
        """The next matched range, asset or variable, or the zeros at the end of the file."""
        near = [a for a, _ in overlay.taken if a > at] + [s for s in overlay.stops if s > at]
        return min([*near, end + -end % 4])

    for kind in ("unit", "pages", "tim", "model"):
        at = 0
        while at < end:
            size = measure(kind, data, at) if overlay.free(at, at + 12) else 0
            if size and overlay.free(at, at + size):
                claim(at, size, kind, True)
                at += size + -size % 4
            else:
                at += 4
    for at in sorted(overlay.stops):
        if at >= end or at % 4 or not overlay.names(at) or not overlay.free(at, at + 4):
            continue
        name = overlay.names(at)[0]
        if name.startswith("Magic"):
            continue  # a function without a source
        for kind, pattern in (("shape", SHAPE), ("animation", ANIMATION)):
            if pattern.search(name):
                sized = kind in SIZES
                claim(at, measure(kind, data, at) if sized else next_thing(at) - at, kind, sized)
                break
    # A shape that nothing uses is as long as the used one next to it
    for at, size in list(left_over(overlay)):
        near = {n for a, n, kind, _ in found if kind == "shape" and at in (a + n, a - n)}
        if size in near:
            claim(at, size, "shape", False)
    return sorted(found)


def left_over(overlay):
    """Ranges that nothing explains, without the zeros at the end and alignment."""
    end = len(overlay.data.rstrip(b"\0"))
    at = 0
    for start, stop in [*sorted(overlay.taken), (end, end)]:
        if start - at > 3 and any(overlay.data[at:start]):
            yield at, start - at
        at = max(at, stop)


def load(folder, version):
    """The effects of a version that do not share their source with the demo."""
    plan = json.loads((folder / f"{version}.json").read_text())
    modules = json.loads(Path(f"build/{version}/disc.json").read_text())["modules"]
    result = {}
    for module, info in sorted(modules.items()):
        if module in plan["effects"]:
            data = Path(info["path"]).read_bytes()
            result[module] = Overlay(module, plan, data, info["origin"])
            result[module].symbols = map_symbols(plan, module)
    return result


class Asset:
    """An asset of one version, with what the other versions must agree on."""

    def __init__(self, overlay, prefix, number, at, size, kind, sized):
        self.at = at
        self.size = size
        self.kind = kind
        self.sized = sized
        self.part = 0  # number of the file
        names = overlay.names(at)
        names = [n for n in names if n not in PARTS] or names
        inside = [n for t in (overlay.code, overlay.pointers) for n in t if at < t[n] < at + size]
        if names:
            self.name = names[0]
        elif inside and kind == "model":  # the code only uses its vertices
            self.name = min(inside) + "Model"
        else:
            name = f"g_{prefix}Unused{kind.capitalize()}{number}"
            self.name = RECOGNIZED.get(name, name)
        self.places = self.find_places(overlay)

    def find_places(self, overlay):
        """Ways to name the address, the best first."""
        places = []
        if overlay.symbols.get(self.name) == overlay.origin + self.at:
            places.append("@")
        for name, base in sorted(overlay.code.items(), key=lambda item: item[::-1]):
            if name not in overlay.symbols:
                continue
            end = next((b for a, b in overlay.taken if a <= base < b), base)
            for at in range(base, min(end, base + 0x80) - 3, 4):
                if struct.unpack_from("<I", overlay.data, at)[0] == overlay.origin + self.at:
                    places.append(f"*{name}+{at - base:#x}")
        return [*places, hex(overlay.origin + self.at)]

    def count(self):
        return self.kind if self.sized else str(self.size // struct.calcsize(layout_of(TYPES[self.kind][0])))


def effect_prefix(module):
    return "".join(word.capitalize() for word in module.removeprefix("magic_").split("_"))


def assets_of(overlay, module):
    unnamed = Counter()
    assets = []
    for at, size, kind, sized in find_assets(overlay):
        if at % 4 or size % 4:
            raise ValueError(f"{module}: {kind} at {at:#x} is not aligned")
        if not overlay.names(at):
            unnamed[kind] += 1
        assets.append(Asset(overlay, effect_prefix(module), unnamed[kind], at, size, kind, sized))
    # Data of another file between two assets, so the assets are of two files as well
    own = {asset.at for asset in assets}
    others = [start for start, _ in overlay.taken if start not in own]
    for last, asset in zip(assets, assets[1:]):
        asset.part = last.part + any(last.at < start < asset.at for start in others)
    return assets


def version_list(some, all_):
    """The versions column for some of the versions that have the effect."""
    others = [v for v in all_ if v not in some]
    if not others:
        return "*"
    return "!" + ",".join(others) if len(others) < len(some) else ",".join(some)


def rows_of(module, versions, everyone):
    """Rows for versions (name -> assets) that have the same assets in the same order."""
    rows = []
    behind = None
    for same in zip(*versions.values()):
        first = same[0]
        type_ = TYPES[first.kind][0]
        groups = {}  # place and count -> versions
        common = [p for p in first.places if all(p in a.places for a in same)]
        if common and common[0][:2] == "0x" or not common:
            follows = behind and all(a.at == b for a, b in zip(same, behind))
            common = ["+"] if follows else common
        for version, asset in zip(versions, same):
            place = common[0] if common else asset.places[-1]
            groups.setdefault((place, asset.count()), []).append(version)
        for (place, count), some in groups.items():
            rows.append(f"{module} {version_list(some, everyone)} {place} {type_} {count} {first.name}")
        behind = [a.at + a.size for a in same]
    return rows


def definitions(module, assets):
    lines = []
    for asset in assets:
        buffer = BUFFERS.get((module, asset.name))
        length = f"{buffer // WIDTHS[TYPES[asset.kind][1]]:#x}" if buffer else ""
        lines += [f"{TYPES[asset.kind][1]} {asset.name}[{length}] = {{", f'#include "{module}/{asset.name}.inc"', "};", ""]
    return lines[:-1]


def describe(module, versions):
    """Rows of the list and the C sources for an effect. versions has the assets of every version."""
    groups = {}
    for version, assets in versions.items():
        groups.setdefault(tuple((a.name, a.kind, a.part) for a in assets), {})[version] = assets
    everyone = list(versions)
    rows = [row for group in groups.values() for row in rows_of(module, group, everyone)]
    effect = module.removeprefix("magic_")
    head = [
        "//! PSYQ=3.3 CC1=2.6.3",
        f"// The pictures, models and animations of the effect {effect}, extracted from the disc.",
        "#include <libgte.h>",
        '#include "common.h"',
        "",
    ]
    own = later = versions[everyone[0]]
    if len(groups) > 1:
        # Only the first release differs
        group = next(group for group in groups.values() if "JP" in group)
        if len(groups) != 2 or len(group) != 1:
            raise ValueError(f"{module}: the later releases have different assets")
        own = group["JP"]
        later = next(iter(next(g for g in groups.values() if g is not group).values()))
    sources = []
    for part in range(max((a.part for a in [*own, *later]), default=0) + 1):
        lines, first = (definitions(module, [a for a in assets if a.part == part]) for assets in (later, own))
        if lines != first:
            lines = ["#ifdef RETAIL_JP", *first, "#else", *lines, "#endif"]
        sources.append("\n".join(head + lines) + "\n")
    return rows, sources


def check(module, version, overlay, assets, rows):
    """The rows must lead to what was found, apart from matched code and data and from each other."""
    placed, missing = place_assets(rows, version, module, overlay.symbols, overlay.data, overlay.origin)
    if missing:
        raise ValueError(f"{module} {version}: no place for {missing}")
    found = [(a.name, a.at, a.size) for a in assets]
    listed = [
        (name, int(at, 16) - overlay.origin, int(count) * struct.calcsize(layout_of(type_)))
        for _, at, type_, count, name in placed
    ]
    if listed != found or len({name for name, *_ in listed}) != len(listed):
        wrong = [pair for pair in zip(listed, found) if pair[0] != pair[1]]
        raise ValueError(f"{module} {version}: the rows lead elsewhere: {wrong[:3]}")
    for asset in assets:
        end = asset.at + BUFFERS.get((module, asset.name), asset.size)
        behind = asset.at + asset.size
        if end > behind and (any(overlay.data[behind:end]) or not overlay.free(behind, end)):
            raise ValueError(f"{module} {version}: {asset.name} is not a buffer up to {end:#x}")
    spans = sorted(overlay.taken)
    for (_, end), (start, _) in zip(spans, spans[1:]):
        if start < end and any(a <= start < a + n for _, a, n in found):
            raise ValueError(f"{module} {version}: overlapping ranges at {start:#x}")


@cache
def source_words(path):
    """Words of a source and of the headers next to it. A name that a macro puts together counts as its prefix."""
    if not path.is_file():
        return frozenset()
    text = path.read_text()
    words = set(re.findall(r"\w+", text))
    for name in re.findall(r'#include "([^"]+\.[ch])"', text):
        words |= source_words((path.parent / name).resolve())
    return frozenset(words)


def stale_rows(lines, units, folder=Path("src/retail/magic")):
    """Rows of effects whose place is a name that no unit of the effect has, for example after a rename."""
    stale = []
    for line in lines:
        row = line.split("#")[0].split()
        if not row or row[0] not in units or row[2][0] not in "@*":
            continue
        name = row[5] if row[2] == "@" else re.match(r"\*+(\w+)", row[2])[1]
        words = set().union(*(source_words(folder / f"{unit}.c") for unit in units[row[0]]))
        if name not in words and name.rstrip("0123456789") not in words:
            stale.append(line)
    return stale


def main():
    folder = Path(sys.argv[1])
    write = "--write" in sys.argv
    effects = {}
    overlays = {}
    for version in VERSIONS:
        if not (folder / f"{version}.json").exists():
            continue
        overlays[version] = load(folder, version)
        totals = Counter()
        numbers = Counter()
        for module, overlay in overlays[version].items():
            assets = assets_of(overlay, module)
            effects.setdefault(module, {})[version] = assets
            for asset in assets:
                totals[asset.kind] += asset.size
                numbers[asset.kind] += 1
        parts = ", ".join(f"{numbers[k]} {k} {totals[k]}" for k in TYPES if numbers[k])
        print(f"{version}: {sum(totals.values())} bytes to extract: {parts}")
    listing = [BEGIN]
    sources = {}
    for module, versions in sorted(effects.items()):
        if not any(versions.values()):
            continue
        rows, parts = describe(module, versions)
        for version, assets in versions.items():
            check(module, version, overlays[version][module], assets, rows)
        listing += rows
        for number, source in enumerate(parts, 1):
            name = f"{module.removeprefix('magic_')}_assets{number if number > 1 else ''}.c"
            sources[f"src/retail/{module}/{name}"] = source
    print(f"{len(listing) - 1} rows, {len(sources)} sources")
    if not write:
        return
    text = ASSET_LIST.read_text().split(BEGIN)[0].rstrip("\n")
    ASSET_LIST.write_text(text + "\n\n" + "\n".join(listing) + "\n")
    known = DATA_LIST.read_text().splitlines()
    for path, source in sources.items():
        Path(path).parent.mkdir(exist_ok=True)
        Path(path).write_text(source)
        if path not in known:
            near = [i for i, line in enumerate(known) if line.startswith(str(Path(path).parent) + "/")]
            before = [i + 1 for i in near if "_assets" in known[i]]  # the parts in their order
            known.insert(before[-1] if before else near[0] if near else len(known), path)
    DATA_LIST.write_text("\n".join(known) + "\n")


if __name__ == "__main__":
    main()
