#!/usr/bin/env python3
"""extract_assets.py <version> <module>: textures, models and animations as C initialisers.

They come from the disc and are not part of this repository. configs/<version>/assets.txt lists them,
one `<module> <address> <type> <count> <name>` per line, and the C file that owns one says

    u_long g_FireTexture[] = {
    #include "magic_fire/g_FireTexture.inc"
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
    """A texture: a header, a palette if there is one, and the pixels, each with its place in the VRAM."""
    magic, flags = struct.unpack_from("<2I", data, offset)
    if magic != 0x10 or flags & ~0xF or flags & 7 > 4:
        raise ValueError(f"no TIM at {offset:#x}")
    size = 8
    for _ in range(2 if flags & 8 else 1):
        length, x, y, width, height = struct.unpack_from("<I4H", data, offset + size)
        # The file of a summoned unit has a palette and an empty picture
        empty = width * height == 0 and not (flags & 8 and size > 8)
        if x >= 1024 or y >= 512 or not 0 <= length - 12 - 2 * width * height < 4 or empty:
            raise ValueError(f"no TIM at {offset:#x}")
        size += length
    return size


def pages_size(data, offset):
    """Several pictures: their number and the word where each begins, a TIM, then a RECT with pixels each."""
    (count,) = struct.unpack_from("<I", data, offset)
    if not 2 <= count <= 16:
        raise ValueError(f"no pictures at {offset:#x}")
    first, *others = (4 * word for word in struct.unpack_from(f"<{count}I", data, offset + 4))
    size = 4 + 4 * count
    if first != size:
        raise ValueError(f"no pictures at {offset:#x}")
    size += tim_size(data, offset + first)
    for start in others:
        if start != size:
            raise ValueError(f"no pictures at {offset:#x}")
        width, height = struct.unpack_from("<2H", data, offset + start + 4)
        size += 8 + 2 * width * height
    return size


# The faces of a model as (bytes, corners): textured triangles and quads, shaded triangles and quads.
# With a colour in every textured face these are longer, and the lists of shaded ones are empty.
FACES = ((16, 3), (20, 4), (20, 3), (24, 4))
COLOURED_FACES = ((20, 3), (24, 4))


def skip_faces(data, at, vertices, lists):
    """The end of the lists of faces that begin at an offset, or None if they do not fit the vertices."""
    for number, (size, corners) in enumerate(lists):
        # The other half of the word is the texture page of the whole model
        paged = number == 0 or lists is COLOURED_FACES
        if at + 4 > len(data):
            return None
        (count,) = struct.unpack_from("<H" if paged else "<I", data, at)
        at += 4
        if count > 4000 or at + count * size > len(data):
            return None
        for face in range(at, at + count * size, size):
            if any(v >= vertices or v % 8 for v in struct.unpack_from(f"<{corners}H", data, face)):
                return None
        at += count * size
    return at


def model_size(data, offset):
    """A model as BattleModelAddPrims draws it: the size of the vertices, the vertices, four lists of faces."""
    (vertices,) = struct.unpack_from("<I", data, offset)
    start = offset + 4 + vertices
    if vertices % 8 or not 24 <= vertices <= 0x8000:
        raise ValueError(f"no model at {offset:#x}")
    for lists in (FACES, COLOURED_FACES):
        end = skip_faces(data, start, vertices, lists)
        if end is None:
            continue
        if lists is FACES and end > start + 16:
            return end - offset
        code = data[start + 15 : start + 16]  # GP0 code in the colour of the first face
        if lists is COLOURED_FACES and code and code[0] & 0xFC == 0x24 and data[end : end + 8] == bytes(8):
            return end + 8 - offset
    raise ValueError(f"no model at {offset:#x}")


def unit_parts(data, offset):
    """Where the parts of a unit file begin: a summoned unit, or the animations of a caster."""
    count, first = struct.unpack_from("<2I", data, offset)
    if not 2 <= count <= 64 or first != 4 + 4 * count:
        raise ValueError(f"no unit file at {offset:#x}")
    parts = struct.unpack_from(f"<{count}I", data, offset + 4)
    if list(parts) != sorted(parts) or offset + parts[-1] + 4 > len(data):
        raise ValueError(f"no unit file at {offset:#x}")
    return parts


def animation_size(data, offset):
    """An animation as BattleModelReadAnimStream reads it: the size of the stream, which begins 5 bytes in."""
    (length,) = struct.unpack_from("<H", data, offset + 2)
    return (5 + length + 3) & ~3 if length else 4


def unit_size(data, offset):
    """The last part is the picture of a summoned unit, or an animation of a caster."""
    last = unit_parts(data, offset)[-1]
    if struct.unpack_from("<I", data, offset + last)[0] == 0x10:
        return last + tim_size(data, offset + last)
    return last + animation_size(data, offset + last)


# Content that says itself how long it is: (data, offset) -> bytes
SIZES = {
    "tim": tim_size,
    "pages": pages_size,
    "model": model_size,
    "unit": unit_size,
    "animation": animation_size,
}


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
        if offset < header or end > len(data):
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
