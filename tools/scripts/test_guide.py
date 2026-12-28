"""Run the linked Guide startup, file index and page transitions in R3000 memory."""

import json
import struct
import unittest
from pathlib import Path

from elftools.elf.elffile import ELFFile

from extra_discs import images, verify
from ff7_lzss import expand
from guide_assets import chunks, members, monster_tables
from ps1_test import LinkedGame
from retail import ROOT, header, read_directory, read_extent


class Guide(LinkedGame):
    @classmethod
    def setUpClass(cls):
        path = images(ROOT / "disc")["GUIDE", 4]
        cls.sym, cls.functions, cls.entries = verify("GUIDE", path)
        with path.open("rb") as f:
            boot, entries = read_directory(f)
            exe = read_extent(f, *entries[boot])
            cls.resources = {k: read_extent(f, *entries[k]) for k in ("FF_SYS.LPK", "TEXT/MLIST.LPK")}
        base, _, cls.gp = header(exe)
        # Keep the original data. Only enter code from checked, linked objects.
        image = bytearray(exe[0x800:])
        for unit in json.loads(Path("configs/GUIDE/main.json").read_text())["units"]:
            with Path(f"build/GUIDE/main/{unit}.elf").open("rb") as f:
                text = ELFFile(f).get_section_by_name(".text")
                offset = text["sh_addr"] - base
                image[offset:offset + text.data_size] = text.data()
        cls.images = {base: image}

    def setUp(self):
        super().setUp()
        self.calls = []
        for name, addr in self.sym.items():
            if name.startswith("Guide") and name not in self.functions:
                self.services[addr] = lambda *args, n=name: self.calls.append((n, args)) or 0
        self.services[self.sym["strstr"]] = self.find_signature

    def find_signature(self, text, signature, *_):
        self.assertEqual(self.mem.read_bytes(signature, 7), b"FFPDIS\0")
        pos = self.mem.read_bytes(text, 16).find(b"FFPDIS")
        return 0 if pos < 0 else text + pos

    def test_packed_icons(self):
        for packed in members(self.resources["FF_SYS.LPK"]):
            expected = bytearray()
            expand(packed, expected)
            self.assertEqual(expected[:4], b"\x10\0\0\0")
            self.mem.write_bytes(0x80100000, packed)
            size = self.call(self.sym["GuideUnpack"], len(packed), 0x80100000, 0x80120000)
            self.assertEqual(size, len(expected))
            self.assertEqual(self.mem.read_bytes(0x80120000, size), expected)

    def test_monster_stream(self):
        s, m = self.sym, self.mem
        data = self.resources["TEXT/MLIST.LPK"]
        expected, end = chunks(data)
        self.assertEqual(end, 0xA800)
        self.assertEqual(len(expected), 296 * 724)
        self.call(s["GuideBeginStream"], 0x8017FE90)
        for i in range(42):
            m.write_bytes(0x80100000, data[i * 1024:(i + 1) * 1024])
            left = self.call(s["GuideUnpackChunk"], 0x80100000)
            self.assertEqual(left, 41 - i)
        self.assertEqual(self.call(s["GuideStreamSize"]), len(expected))
        self.assertEqual(m.read_bytes(0x8017FE90, len(expected)), expected)

    def test_monster_orders(self):
        s, m = self.sym, self.mem
        records, areas, tables = monster_tables(self.resources["TEXT/MLIST.LPK"])
        m.write32(s["g_Monsters"], 0x8017FE90)
        m.write_bytes(0x8017FE90, records)
        for i, ids in enumerate(tables.values()):
            m.write_bytes(0x801B5E90 + i * 2048, struct.pack("<296I", *ids))
            self.assertEqual(ids.count(48), 2)
            self.assertNotIn(49, ids)

        def run(mode, reverse, length=296):
            m.write32(s["g_MonsterSort"], mode)
            m.write32(s["g_MonsterReverse"], reverse)
            self.call(s["GuideListMonsters"])
            if mode == 0:
                length = m.read32(s["g_MonsterCount"])
            return struct.unpack(f"<{length}H", m.read_bytes(s["g_MonsterList"], length * 2))

        for mode, key in enumerate(("Name", "Level", "EXP", "HP", "MP"), 1):
            ids = tuple(range(296)) if mode == 1 else tables[key]
            self.assertEqual(run(mode, 0), ids)
            self.assertEqual(run(mode, 1), ids[::-1])
        for area, expected in ((54, 49), (71, 48)):
            self.assertTrue(areas[32 * area])
            m.write32(s["g_MonsterArea"], area)
            m.write32(s["g_MonsterScroll"], 9)
            ids = run(0, 0)
            self.assertIn(expected, ids)
            self.assertEqual(m.read32(s["g_MonsterScroll"]), 0)
            self.assertEqual(run(0, 1), ids)

    def test_startup(self):
        s, m = self.sym, self.mem
        self.call(s["GuideMain"])
        files = [args for name, args in self.calls if name == "GuideFindFile"]
        self.assertEqual(len(files), 39)
        indexed = set()
        for i, (entry, path, *_) in enumerate(files):
            self.assertEqual(entry, s["g_FileIndex"] + i * 24)
            raw = m.read_bytes(path, 64).split(b"\0")[0].decode("ascii")
            self.assertTrue(raw.endswith(";1"))
            indexed.add(raw[1:-2].replace("\\", "/"))
        self.assertEqual(set(self.entries) - indexed, {"DUMMY3M.DA", "SYSTEM.CNF", "SLPS_010.60"})
        self.assertEqual(len(indexed), len(files))
        self.assertEqual(m.read32(s["g_RequestedPage"]), s["g_OpeningPage"])
        self.assertEqual(m.read32(s["g_CurrentPage"]), 0)
        self.assertEqual(m.read32(s["g_PageChange"]), 1)
        self.assertEqual(m.read32(s["g_Resuming"]), 0)
        self.assertIn("GuideInitAudio", [name for name, _ in self.calls])
        self.assertEqual(self.calls[-1], ("GuideFrameLoop", (512, 240, 0, s["GuideUpdateFrame"])))

    def test_resume_only_at_start_of_block(self):
        s, m = self.sym, self.mem
        block = 0x801F8000
        m.write32(block + 128 + 28, s["g_OpeningPage"])
        m.write32(s["g_Config"], 0)
        m.write32(s["g_Config"] + 28, s["g_Signature"])
        for offset in (1, 0):
            self.calls.clear()
            m.write_bytes(block, b"!" * offset + b"FFPDIS\0")
            m.write8(s["g_SavedFirstByte"], 0x77)
            m.write32(s["g_RequestedPage"], 0)
            self.call(s["GuideStartWithBlock"], s["g_Config"], block)
            self.assertEqual(m.read32(s["g_ResumeValues"]), block + 16)
            self.assertEqual(m.read32(s["g_ResumePage"]), block + 128)
            self.assertEqual(m.read32(s["g_Resuming"]), int(offset == 0))
            self.assertEqual(m.read8(block), 0x77 if offset == 0 else ord("!"))
            self.assertEqual(self.call(s["GuideRequestedPage"]), 0 if offset else s["g_OpeningPage"])
            self.assertEqual(self.calls, [])

    def test_resume_round_trip(self):
        s, m = self.sym, self.mem
        block, fields = 0x801F8000, 0x801F9000
        # The table selects two non-contiguous words in reverse address order.
        first, second = fields + 32, fields + 16
        state = bytes(range(20))

        def copy_signature(dst, src, *_):
            self.assertEqual((dst, src), (block, s["g_Signature"]))
            m.write_bytes(dst, m.read_bytes(src, 7))
            return dst

        self.services[s["strcpy"]] = copy_signature
        m.write32(s["g_Config"] + 28, s["g_Signature"])
        self.call(s["GuideStartWithBlock"], s["g_Config"], block)
        m.write32(s["g_ResumeCount"], 2)
        m.write32(s["g_ResumeFields"], fields)
        m.write_bytes(fields, struct.pack("<II", first, second))
        m.write32(first, 77)
        m.write32(second, 99)
        m.write_bytes(s["g_PageState"], state)
        m.write32(s["g_PageCounter"], 123)
        m.write32(s["g_PageTimer"], 456)
        m.write32(s["g_CurrentPage"], s["g_OpeningPage"])
        self.call(s["GuideSavePage"])
        self.assertEqual(m.read_bytes(block, 7), b"FFPDIS\0")
        self.assertEqual(m.read_bytes(block + 16, 8), struct.pack("<II", 77, 99))
        self.assertEqual(m.read_bytes(block + 128, 32), state + struct.pack("<III", 123, 456, s["g_OpeningPage"]))

        m.write32(first, 0)
        m.write32(second, 0)
        m.write_bytes(s["g_PageState"], bytes(20))
        m.write32(s["g_PageCounter"], 0)
        m.write32(s["g_PageTimer"], 0)
        self.call(s["GuideStartWithBlock"], s["g_Config"], block)
        self.assertEqual(m.read32(s["g_Resuming"]), 1)
        self.assertEqual((m.read32(first), m.read32(second)), (77, 99))
        self.assertEqual(m.read_bytes(s["g_PageState"], 20), state)
        self.assertEqual(m.read32(s["g_PageCounter"]), 123)
        self.assertEqual(m.read32(s["g_PageTimer"]), 456)
        self.assertEqual(self.call(s["GuideCurrentPage"]), 0)
        self.assertEqual(self.call(s["GuideRequestedPage"]), s["g_OpeningPage"])

        m.write32(s["g_ExternalBlock"], 0)
        m.write8(block, ord("!"))
        self.call(s["GuideSavePage"])
        self.assertEqual(m.read_bytes(block, 7), b"\0FPDIS\0")

    def test_request_does_not_replace_active_page(self):
        s, m = self.sym, self.mem
        m.write32(s["g_CurrentPage"], 0x8009C2C8)
        self.call(s["GuideRequestPage"], s["g_OpeningPage"])
        self.assertEqual(self.call(s["GuideRequestedPage"]), s["g_OpeningPage"])
        self.assertEqual(self.call(s["GuideCurrentPage"]), 0x8009C2C8)
        self.assertEqual(m.read32(s["g_PageChange"]), 1)


if __name__ == "__main__":
    unittest.main()
