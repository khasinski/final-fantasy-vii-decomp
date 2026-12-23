#!/usr/bin/env python3
"""extract_assets.py <version> <module>: textures, models and animations as C initialisers.

They come from the disc and are not part of this repository. configs/<version>/assets.txt lists them,
one `<module> <address> <type> <count> <name>` per line, and the C file that owns one says

    u_long fire_texture[] = {
    #include "magic_fire/fire_texture.inc"
    };

For retail there is one list, configs/retail/assets.txt, with rows for all releases:
`<module> <versions> <place> <type> <count> <name>`. retail_match.py extracts them before it compiles.

    versions  * for all, JP,PAL for some, !JP for all others. PAL_ES also stands for its second print.
    place     @ where the matched code uses <name>, + behind the row before it, a number, or
              *symbol+0x8 where the pointer 8 bytes behind a symbol leads, ** where a pointer there leads
    type      one of FORMAT, or the members of a struct in order: s16*3,u32
    count     a number, or one of SIZES if the data says itself how long it is
    name      the C variable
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


def layout_of(type_):
    """The scalars of one element of a type."""
    members = []
    for member in type_.split(","):
        name, _, count = member.partition("*")
        members += [FORMAT[name]] * int(count or 1)
    return "<" + "".join(members)


def tim_size(data, offset):
    """A texture: a header, a palette if there is one, and the pixels."""
    magic, flags = struct.unpack_from("<2I", data, offset)
    if magic != 0x10 or flags & ~0xF:
        raise ValueError(f"no TIM at {offset:#x}")
    size = 8
    for _ in range(2 if flags & 8 else 1):
        size += struct.unpack_from("<I", data, offset + size)[0]
    return size


# Content that says itself how long it is: (data, offset) -> bytes
SIZES = {"tim": tim_size}


def in_version(versions, version):
    version = version.removesuffix("_REV1")  # both prints of the Spanish disc have the same modules
    if versions.startswith("!"):
        return version not in versions[1:].split(",")
    return versions == "*" or version in versions.split(",")


def find_place(place, name, symbols, data, base, behind):
    """Address of an asset, or None if the code that leads to it is not known."""
    if place == "+":
        return behind
    if place == "@":
        return symbols.get(name)
    if place[0] != "*":
        return int(place, 16)
    pointer, _, distance = place.partition("+")
    address = symbols.get(pointer.lstrip("*"))
    if address is None:
        return None
    address += int(distance or "0", 16)
    for _ in range(pointer.count("*")):
        if not 0 <= address - base <= len(data) - 4:
            raise ValueError(f"{name}: {place} is outside the module")
        address = struct.unpack_from("<I", data, address - base)[0]
    return address


def place_assets(lines, version, module, symbols, data, base):
    """Rows of the retail list for one module, as write_assets takes them, and the names without a place."""
    rows = []
    missing = []
    behind = None
    for line in lines:
        row = line.split("#")[0].split()
        if not row or row[0] != module or not in_version(row[1], version):
            continue
        _, _, place, type_, count, name = row
        address = find_place(place, name, symbols, data, base, behind)
        if address is None:
            missing.append(name)
            behind = None
            continue
        element = struct.calcsize(layout_of(type_))
        size = SIZES[count](data, address - base) if count in SIZES else int(count) * element
        if size % element or not 0 <= address - base <= len(data) - size:
            raise ValueError(f"{name}: {size} bytes at {address:#x} do not fit")
        rows.append((module, hex(address), type_, str(size // element), name))
        behind = (address + size + 3) & ~3
    return rows, missing


def write_assets(rows, data, base, out, header=0):
    out.mkdir(parents=True, exist_ok=True)
    for _, address, type_, count, name in rows:
        element = layout_of(type_)
        offset = int(address, 16) - base + header
        end = offset + int(count) * struct.calcsize(element)
        if end > len(data):
            raise ValueError(f"{name}: outside the module")
        sizes = [struct.calcsize(scalar) for scalar in element[1:]]
        text = [
            f"0x{value & (1 << 8 * size) - 1:0{size * 2}X},"
            for values in struct.iter_unpack(element, data[offset:end])
            for size, value in zip(sizes, values)
        ]
        step = PER_LINE[max(sizes)]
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
