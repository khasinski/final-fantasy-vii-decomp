"""Check retail event filenames, the Earth Harp and the track display lists.

Run from the repository root after make verify-retail with the original discs available.
"""

import json
import math
import re
import struct
import unittest
from dataclasses import dataclass
from pathlib import Path

from demo_atlas import kernel, lzs
from disc_compare import images
from extract_iso import read_extent
from retail import BOOT, ROOT, address_map, pick, read_directory, unpack


@dataclass
class DiscFile:
    """In-memory input for the same decoders used by the demo atlas."""

    data: bytes

    def read_bytes(self):
        return self.data


def read_file(version, name):
    with pick(version).open("rb") as disc:
        _, files = read_directory(disc)
        (extent,) = (value for path, value in files.items() if path.endswith("/" + name))
        return read_extent(disc, *extent)


def symbol(version, name):
    units = json.loads(address_map(version).read_text())["units"]
    (value,) = {
        group["addresses"][name]
        for unit in units.values()
        for group in unit.get("groups", [unit])
        if name in group["addresses"]
    }
    return int(value, 16)


def courses(version):
    data = read_file(version, "CHOCOBO.DAT")
    if version == "JP":
        return data[:250 * 2048], data[314 * 2048:526 * 2048]

    def decode(sector):
        pos = sector * 2048
        (length,) = struct.unpack_from("<I", data, pos)
        return lzs(DiscFile(data[pos:pos + 4 + length]))

    return decode(0), decode(171 if version in ("USA", "PAL", "JP_INT") else 168)


def vertices(record, count):
    # Compare independently of vertex order. The extra halfword holds colour or texture data.
    return tuple(sorted(struct.unpack_from("<hhh", record, i * 8) for i in range(count)))


def has_area(points):
    vectors = [tuple(x - y for x, y in zip(point, points[0])) for point in points[1:]]
    return any(a[k] * b[k - 1] != b[k] * a[k - 1]
               for a in vectors for b in vectors for k in range(3))


class Findings(unittest.TestCase):
    def test_event_file_index(self):
        # Reconstruct the table from the ISO entries alone, without the game's LBA macros.
        def records(files, paths):
            data = bytearray()
            for path in paths:
                lba, size = files[path]
                data += struct.pack("<II", lba, (size + 2047) // 2048 * 2048)
            return data

        header = (ROOT / "include/PREVIEWS/magic/event_files.h").read_text()
        names = re.findall(r"^\s*EVENT_FILE_(\w+),", header, re.M)
        self.assertEqual(len(names), 29)
        discs = images(ROOT / "disc")
        for version in BOOT:
            with self.subTest(version=version):
                with discs[version, 1].open("rb") as disc:
                    _, files = read_directory(disc)
                    battle = unpack(read_extent(disc, *files["BATTLE/BATTLE.X"]))
                table = records(files, (f"MAGIC/{name}.LZS" for name in names))
                if version != "JP" and (version, 3) in discs:
                    with discs[version, 3].open("rb") as third:
                        _, files = read_directory(third)
                    table += records(files, (f"SNOVA/SNOVA{i}.LZS" for i in range(16)))
                self.assertEqual(battle.count(table), 1)

    def test_harp(self):
        for version in BOOT:
            with self.subTest(version=version):
                items = kernel(DiscFile(read_file(version, "KERNEL.BIN")))[4]
                self.assertEqual(len(items), 128 * 28)
                self.assertEqual(struct.unpack_from("<H", items, 10)[0], 0xFFF8)
                (mask,) = struct.unpack_from("<H", items, 0x67 * 28 + 10)
                self.assertEqual(mask, 0xFFFE if version == "JP" else 0xFFFF)
                self.assertEqual(mask & 4, 4)
                info = json.loads(Path(f"build/{version}/disc.json").read_text())["modules"]["itemmenu"]
                menu = Path(info["path"]).read_bytes()
                harp = menu.find(struct.pack("<I", 0x34020067))  # li v0, ITEM_EARTH_HARP
                if version in ("JP", "JP_INT"):
                    self.assertEqual(harp, -1)
                    continue
                self.assertEqual(harp, 0x1AEC if version.startswith("PAL_ES") else 0x1B1C)

                def word(offset):
                    return struct.unpack_from("<I", menu, offset)[0]

                def call(offset):
                    op = word(offset)
                    self.assertEqual(op >> 26, 3)
                    return (info["origin"] & 0xF0000000) | ((op & 0x3FFFFFF) << 2)

                guard = call(harp - 24) - info["origin"]
                self.assertEqual(call(guard + 12), symbol(version, "SysMenuGetInventoryRestrictionMask"))
                self.assertEqual(word(guard + 24), 0x34020046)  # Tent
                self.assertEqual(word(guard + 32), 0x34020062)  # Save Crystal
                self.assertEqual(word(harp - 16), 0x30420004)  # andi v0,v0,4
                self.assertEqual(word(harp - 12) >> 16, 0x1440)  # bnez v0
                self.assertGreater((word(harp - 12) & 0xFFFF) * 4 - 8, 124)
                self.assertEqual(word(harp + 4), 0x16820030)  # bne s4,v0
                self.assertEqual(word(harp + 16), 0x34040107)  # sound

                # Resolve constant addresses and values used by the ten stores.
                registers = {0: 0}
                writes = {}
                save = symbol(version, "Savemap")
                for offset in range(harp + 20, harp + 124, 4):
                    op = word(offset)
                    source, dest, imm = (op >> 21) & 31, (op >> 16) & 31, op & 0xFFFF
                    if op >> 26 == 15:  # lui
                        registers[dest] = imm << 16
                    elif op >> 26 == 13:  # ori
                        registers[dest] = registers[source] | imm
                    else:
                        self.assertIn(op >> 26, (40, 43))  # sb, sw
                        address = registers[source] + ((imm ^ 0x8000) - 0x8000)
                        writes[address - save] = (op >> 26, registers[dest])
                self.assertEqual(writes, {
                    84 + 132 * slot + field: (43 if field == 60 else 40, value)
                    for slot in (6, 7)
                    for field, value in ((0, slot), (1, 1), (14, 1), (15, 255), (60, 0xFFFFFF))
                })

    def test_courses(self):
        baseline = {}
        for version in BOOT:
            for index, data in enumerate(courses(version)):
                with self.subTest(version=version, course=index):
                    header = struct.unpack_from("<17I", data)
                    offsets = [address - 0x80110000 for address in header]
                    segments = data[offsets[2]:offsets[2] + header[0] * 24]
                    starts = struct.unpack_from(f"<{header[0]}h", data, offsets[7])
                    commands = data[offsets[8]:offsets[2]]
                    stream = [word for word, in struct.iter_unpack("<I", commands)]
                    self.assertEqual(stream.pop(), 0xFFFFFFFF)
                    self.assertEqual(len(stream), (15415, 12169)[index])
                    self.assertEqual(min(starts), 0)
                    self.assertLess(max(starts), len(stream))
                    self.assertEqual({word >> 16 & 255 for word in stream}, {0, 1, 33})
                    edges = [struct.unpack_from("<hhh", segments, i * 24) for i in range(header[0])]
                    tables = [segments, starts, commands]
                    bins = [0] * 10
                    for kind, field, size, count in ((0, 6, 28, 3), (1, 4, 40, 4), (33, 12, 22, 1)):
                        n = header[field - 1]
                        pos = offsets[field]
                        table = data[pos:pos + size * n]
                        self.assertEqual(len(table), size * n)
                        tables.append(table)
                        used = {w & 0xFFFF for w in stream if w >> 16 & 255 == kind}
                        self.assertLess(max(used), n)
                        missing = set(range(n)) - used
                        points = [vertices(table[i:i + size], count) for i in range(0, len(table), size)]
                        omitted = {points[i] for i in missing}
                        self.assertTrue(omitted.isdisjoint(points[i] for i in used))
                        if count > 1:
                            self.assertTrue(all(has_area(p) for p in omitted))
                        expected = {0: ((33, 33), (31, 20)), 1: ((3, 3), (0, 0)), 33: ((2, 2), (1, 1))}
                        self.assertEqual((len(missing), len(omitted)), expected[kind][index])
                        for i in missing:
                            center = [sum(axis) / count for axis in zip(*points[i])]
                            nearest = min(range(len(edges)), key=lambda k: math.dist(edges[k], center))
                            bins[nearest * 10 // len(edges)] += 1
                    self.assertTrue(tables == baseline.setdefault(index, tables), "Track tables differ")
                    self.assertEqual(bins, (
                        [0, 5, 0, 0, 0, 7, 2, 1, 1, 22],
                        [0, 0, 0, 0, 1, 1, 3, 1, 8, 18],
                    )[index])


if __name__ == "__main__":
    unittest.main()
