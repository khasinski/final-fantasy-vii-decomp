"""Run the linked Guide startup, file index and page transitions in R3000 memory."""

import json
import math
import struct
import unittest
from pathlib import Path

from elftools.elf.elffile import ELFFile

from extra_discs import DATA_SECTIONS, images, verify
from ff7_lzss import expand
from guide_assets import chunks, members, monster_tables
from ps1_test import LinkedGame
from retail import ROOT, header, read_directory, read_extent
from retail_match import object_code


DISPLAY_UNITS = ("display", "display_matrix", "display_prims", "display_scene", "display_view")
IDENTITY = (4096, 0, 0, 0, 4096, 0, 0, 0, 4096)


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
        # Use the linked code and data, retaining the disc image for the remaining ranges.
        image = bytearray(exe[0x800:])
        for unit in json.loads(Path("configs/GUIDE/main.json").read_text())["units"]:
            with Path(f"build/GUIDE/main/{unit}.elf").open("rb") as f:
                elf = ELFFile(f)
                for name in (".text", *DATA_SECTIONS):
                    section = elf.get_section_by_name(name)
                    if section is not None:
                        offset = section["sh_addr"] - base
                        image[offset:offset + section.data_size] = section.data()
        cls.images = {base: image}
        cls.display = {name for unit in DISPLAY_UNITS for name in object_code(Path(f"build/GUIDE/main/{unit}.o"))[2]}

    def setUp(self):
        super().setUp()
        self.calls = []
        for name, addr in self.sym.items():
            # The display functions run only in the tests that call use_display.
            if name.startswith("Guide") and (name not in self.functions or name in self.display):
                self.services[addr] = lambda *args, n=name: self.calls.append((n, args)) or 0
        for name in ("CdSearchFile", "ResetCallback", "printf", "SetGeomOffset", "SetGeomScreen",
                     "ClearImage", "ClearOTagR", "DrawOTag", "DrawSync", "FntFlush", "FntLoad", "FntOpen",
                     "FntPrint", "GsSetDrawBuffClip", "GsSetDrawBuffOffset", "GsSortClear", "PutDispEnv",
                     "PutDrawEnv", "ResetGraph", "ResetRCnt", "SetDefDispEnv", "SetDefDrawEnv", "SetDispMask",
                     "SetDumpFnt", "SetRCnt", "StartRCnt", "VSync"):
            self.services[self.sym[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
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
        m.write32(s["g_UnpackState"], 7)
        self.assertEqual(self.call(s["GuideUnpackStatus"]), 7)
        self.call(s["GuideBeginStream"], 0x8017FE90)
        self.assertEqual(self.call(s["GuideUnpackStatus"]), 0)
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

    def test_cd_reset_retries(self):
        attempts = []
        self.services[self.sym["CdReset"]] = lambda mode, *_: attempts.append(mode) or 0
        self.assertEqual(self.call(self.sym["CdInit"]), 0)
        self.assertEqual(attempts, [1] * 5)
        self.assertEqual([name for name, _ in self.calls], ["printf"])

    def test_startup(self):
        s, m = self.sym, self.mem
        # GuideRun passes a null stop callback. Check the loop separately with a bounded run.
        self.services[s["GuideFrameLoop"]] = lambda *args: self.calls.append(("GuideFrameLoop", args)) or 0
        self.services[s["CdReset"]] = lambda *a: self.calls.append(("CdReset", a)) or 1
        self.call(s["GuideMain"])
        events = [name for name, _ in self.calls]
        self.assertLess(events.index("CdReset"), events.index("GuideInitPad"))
        self.assertLess(events.index("GuideInitPad"), events.index("CdSearchFile"))
        self.assertEqual(m.read32(s["g_FrameDebug"]), 0)
        self.assertEqual(m.read32(s["g_Packets"]), s["g_RenderBuffer"] + 0x8000)
        self.assertEqual(m.read32(s["g_PacketCapacity"]), 0x21000)
        self.assertNotIn("FntOpen", [name for name, _ in self.calls])
        files = [args for name, args in self.calls if name == "CdSearchFile"]
        self.assertEqual(len(files), 39)
        source, root, *_ = next(args for name, args in self.calls if name == "GuideSetSource")
        self.assertEqual(source, 2)
        self.assertEqual(root, m.read32(s["g_RootPath"]))
        self.assertEqual(m.read_bytes(root, 19), b"E:\\WORK\\FF\\FFDATA\\\0")
        indexed = set()
        for i, (entry, path, *_) in enumerate(files):
            self.assertEqual(entry, s["g_FileIndex"] + i * 24)
            self.assertEqual(path, m.read32(s["g_Paths"] + i * 4))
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

    def test_wipe_geometry(self):
        s, m = self.sym, self.mem
        buffer = 0x80104000
        self.call(s["GuideInitWipeBuffers"], buffer)
        self.assertEqual(m.read32(s["g_Wipe2D"]), buffer)
        self.assertEqual(m.read32(s["g_Wipe3D"]), buffer)
        self.assertEqual(m.read16(s["g_WipeState"]), 1)
        m.write_bytes(buffer, b"\x7f" * 32)
        self.call(s["GuideSetWipeQuad"], buffer, -256, -120, 256, 120)
        self.assertEqual(list(struct.iter_unpack("<4h", m.read_bytes(buffer, 32))),
                         [(x, y, 0, 0x7F7F) for y in (-120, 120) for x in (-256, 256)])
        self.call(s["GuideResetWipeView"])
        self.assertEqual(struct.unpack("<3i", m.read_bytes(s["g_WipeTranslation"], 12)), (0, 0, 512))
        self.assertEqual([name for name, _ in self.calls[-3:]], ["SetGeomOffset", "SetGeomScreen", "VSync"])

    def test_window_text(self):
        s, m = self.sym, self.mem
        window, view, ops, text = range(0x80100000, 0x80104000, 0x1000)
        self.call(s["GuideInitWindow"], window)
        m.write32(window + 8, view)
        m.write32(view + 28, ops)
        events = []

        def bind(offset, fn):
            m.write32(ops + offset, 0x80110000 + offset)
            self.services[0x80110000 + offset] = fn

        bind(48, lambda _, ptr, *_args: events.append(("put", m.read8(ptr))) or 5)
        bind(72, lambda _, fg, bg, *_args: events.append(("colors", fg, bg)) or 0)
        bind(76, lambda _, style, *_args: events.append(("style", style)) or 0)
        bind(80, lambda *_: 3)
        bind(124, lambda *_: 0)
        m.write_bytes(text, b"~o\x03A\0")
        self.call(s["GuidePrintNow"], window, text)
        self.assertEqual(events, [("put", ord("?")), ("put", ord("A"))])
        events.clear()
        m.write32(window + 72, 0x80110100)
        self.services[0x80110100] = lambda _, cmd, i, *_args: events.append(("item", cmd, i)) or 0
        self.call(s["GuidePrintNow"], window, text)
        self.assertEqual(events, [("item", 0, 2), ("style", 0x13), ("put", 32), ("style", 3),
                                  ("put", ord("A")), ("item", 3, 5)])
        events.clear()
        m.write_bytes(text, b"~f\x02\x82\xa0_1@23\0")
        self.call(s["GuidePrintNow"], window, text)
        self.assertEqual(m.read16(window + 26), 10)
        self.assertEqual(events, [("colors", 2, 0xFFFFFFFF), ("put", 0x82), ("item", 3, 5),
                                  ("item", 3, 6), ("put", ord("_")), ("item", 3, 5),
                                  ("put", ord("@")), ("item", 3, 5)])

        m.write32(window + 72, 0)
        m.write32(window + 28, 3)
        m.write32(window + 32, 0x20)
        m.write32(window + 36, 0x80)
        m.write_bytes(text, b"ABCDE\0")
        for frame, expected in enumerate((1, 1, 1, 2)):
            self.assertEqual(self.call(s["GuidePrintText"], window, text, frame), 1)
            self.assertEqual(m.read16(window + 26), expected)
        m.write32(window + 20, 0x80)
        self.call(s["GuidePrintText"], window, text, 4)
        self.assertEqual(m.read16(window + 26), 3)
        m.write32(window + 16, 0x20)
        self.assertEqual(self.call(s["GuidePrintText"], window, text, 5), 0)
        self.assertEqual(m.read16(window + 26), 5)
        self.assertEqual(m.read32(window + 16), 0)

    def test_choice_navigation(self):
        s, m = self.sym, self.mem
        w, view, ops, choices = range(0x80100000, 0x80104000, 0x1000)
        self.call(s["GuideInitWindow"], w)
        m.write32(w + 8, view)
        m.write32(w + 52, choices)
        m.write16(w + 40, 4)
        m.write32(view + 28, ops)
        sounds, labels, focus = [], [], []
        for offset in (56, 72, 76, 88, 92):
            m.write32(ops + offset, 0x80110000)
        self.services[0x80110000] = lambda *_: 0
        m.write32(view + 24, 0x80110004)
        self.services[0x80110004] = lambda _, n, *a: sounds.append(n) or 0
        self.services[s["GuidePrintLabel"]] = lambda _, p, *a: labels.append(p) or 0

        def check(view_ptr, choice, index, state):
            self.assertEqual((view_ptr, choice), (view, choices + index * 32))
            focus.append((index, state))
            return int(index in (0, 2))

        self.services[0x80110008] = check
        for i in range(4):
            m.write_bytes(choices + 32 * i, struct.pack("<8I", 10 + i, 20 + i, 0, i, 0, 0, 0x80110008, 0))

        def step(buttons, frame=1, vertical=1, close=0):
            m.write32(w + 16, buttons)
            result = self.call(s["GuideChoose"], w, 3, vertical, 0x20, 0x40, frame, close)
            self.assertEqual(m.read32(w + 16), 0)
            return result, m.read16(w + 42)

        # The opening scan wraps from disabled item 3 to 0 and ignores pending input.
        self.assertEqual(step(0x20, frame=0), (1, 0))
        self.assertEqual(labels, [10, 21, 22, 23])
        self.assertEqual(focus[:2], [(3, 0), (0, 1)])
        self.assertEqual(sounds, [])
        self.assertEqual(step(0x4000), (1, 2))
        self.assertEqual(focus[-1], (0, 0xFFFFFFFF))
        self.assertEqual(step(0x4000), (1, 2))
        self.assertEqual(step(0x8000, vertical=0), (1, 0))
        self.assertEqual(sounds, [0, 0])
        # A veto keeps the menu open. Confirm takes priority over simultaneous cancel.
        m.write32(choices + 28, 0x80110000)
        self.assertEqual(step(0x20), (1, 0))
        m.write32(choices + 28, 0)
        self.assertEqual(step(0x60), (0, 0))
        self.assertEqual(step(0x40), (0, 0xFFFF))
        self.assertEqual(sounds[-2:], [1, 2])
        self.assertEqual(m.read32(w + 8), view)
        m.write16(w + 46, 0)
        self.assertEqual(step(0x40, close=1), (0, 0xFFFF))
        self.assertEqual(m.read32(w + 8), 0)

    def test_window_lifecycle(self):
        s, m = self.sym, self.mem
        w, view, ops, config, callbacks, parent = range(0x80100000, 0x80106000, 0x1000)
        self.call(s["GuideInitWindow"], w)
        events = []

        def observe(addr, name, result=0):
            def record(*args):
                events.append((name, args[0]))
                if name == "init":
                    self.assertEqual(m.read32(config), 0x80106000)
                return result
            target = 0x80110000 + len(self.services) * 4
            self.services[target] = record
            m.write32(addr, target)

        for offset in (12, 24, 20, 28, 72, 76, 52):
            observe(ops + offset, offset)
        observe(ops + 96, "width", 8)
        observe(ops + 100, "height", 12)
        observe(callbacks, "init")
        observe(callbacks + 4, "update")
        observe(view + 12, "open")
        observe(view + 16, "tick")
        observe(view + 20, "draw")
        m.write_bytes(view, struct.pack("<3I", callbacks, config, 0x43))
        m.write32(config, 0x80107000)
        m.write_bytes(view + 28, struct.pack("<I4h", ops, 50, 40, 10, 4))
        m.write32(s["g_Width"], 512)
        m.write32(s["g_Height"], 224)
        m.write32(s["g_Buffer"], 1)
        m.write16(w + 46, 7)
        self.call(s["GuideOpenWindowScript"], w, view, 0x80106000)
        self.assertEqual(m.read32(config), 0x80107000)
        self.assertEqual(m.read16(w + 46), 0)
        self.assertEqual(m.read32(view + 24), s["GuideScriptNoOp"])
        self.assertEqual(struct.unpack("<4h", m.read_bytes(view + 56, 8)), (-210, -76, 88, 44))
        self.assertEqual([e[0] for e in events],
                         [12, 24, 20, 28, 72, 76, "width", "height", "height", "init", "open"])
        # Of three saved windows only the visible, distinct parent should draw.
        for saved, flags in ((parent, 1), (parent, 0), (view, 1)):
            m.write32(w + 8, saved)
            self.call(s["GuidePushWindow"], w, flags)
        m.write32(parent + 28, ops)
        m.write16(parent + 60, 0)
        events.clear()
        self.call(s["GuideDrawWindow"], w)
        self.assertEqual(events, [(52, view + 108), ("draw", w), (52, parent + 108)])
        self.assertEqual([args[:2] for name, args in self.calls if name == "GuideDrawBorder"],
                         [(view + 52, s["g_OrderingTables"] + 20)] * 2)
        events.clear()
        self.call(s["GuideUpdateWindow"], w)
        self.assertEqual(events, [("tick", w), ("update", w)])
        m.write32(view + 16, s["GuideCloseWindow"])
        events.clear()
        self.call(s["GuideUpdateWindow"], w)
        self.call(s["GuideDrawWindow"], w)
        self.assertEqual(m.read32(w + 8), 0)
        self.assertFalse(events)

    def test_window_returns(self):
        s, m = self.sym, self.mem
        w = 0x80100000
        self.call(s["GuideInitWindow"], w)
        m.write16(w + 46, 0)
        for i in (0, 1):
            m.write32(w, 0x80101000 + i * 12)
            m.write16(w + 4, 17 + i)
            m.write32(w + 8, 0x80102000 + i * 512)
            m.write16(w + 12, 3 + i)
            m.write16(w + 14, 5 + i)
            m.write16(w + 26, 7 + i)
            m.write32(w + 42, 0xFFFE0009 + i)
            m.write32(w + 52, 0x80103000 + i * 4)
            self.call(s["GuidePushWindow"], w, i)
            self.assertEqual(m.read32(w + 332 + 32 * i + 16), i)
        for i in (1, 0):
            m.write_bytes(w, bytes(16))
            m.write16(w + 26, 0)
            m.write32(w + 42, 0)
            m.write32(w + 52, 0)
            self.call(s["GuidePopWindow"], w)
            self.assertEqual(m.read16(w + 46), i)
            self.assertEqual(m.read32(w), 0x80101000 + i * 12)
            self.assertEqual(m.read16(w + 4), 17 + i)
            self.assertEqual(m.read32(w + 8), 0x80102000 + i * 512)
            self.assertEqual(m.read16(w + 12), 4 + i)
            self.assertEqual(m.read16(w + 14), 5 + i)
            self.assertEqual(m.read16(w + 26), 7 + i)
            self.assertEqual(m.read32(w + 42), 0xFFFE0009 + i)
            self.assertEqual(m.read32(w + 52), 0x80103000 + i * 4)

    def test_window_script(self):
        s, m = self.sym, self.mem
        window, view, ops, script, config, args = range(0x80100000, 0x80106000, 0x1000)
        self.call(s["GuideInitWindow"], window)
        self.call(s["GuideSetWindowCallback"], window)
        self.assertEqual(struct.unpack("<5I", m.read_bytes(window + 56, 20)),
                         (window + 76, window + 332, window + 844, window + 1100, s["GuideListCommand"]))
        m.write32(window + 8, view)
        m.write32(view + 28, ops)
        layouts = []
        m.write32(ops + 132, 0x80110000)
        self.services[0x80110000] = lambda *a: layouts.append(a) or 0
        # The terminator tests only the low byte. The wait opcode reads three callbacks.
        m.write_bytes(script, struct.pack("<9I", s["GuideWaitForInput"], 0, args,
                                          0x80110100, 0, args, 0, 0x1FF, 0))
        m.write_bytes(config, struct.pack("<4Ii", script, 3, 0x80, 0x20, -8))
        self.call(s["GuideLoadScript"], window, config)
        self.assertEqual(m.read16(window + 4), 2)
        self.assertEqual(layouts, [(view + 108, 1, 8, 1)])
        self.assertEqual(struct.unpack("<3I", m.read_bytes(window + 28, 12)), (3, 0x80, 0x20))
        m.write32(config + 16, 6)
        m.write32(view + 8, 0x40)
        self.call(s["GuideLoadScript"], window, config)
        self.assertEqual(layouts[-1], (view + 108, 6, 0, 0))
        for i, value in enumerate((2, 0x20, 0x80)):
            address = 0x80110200 + 4 * i
            m.write32(args + 4 * i, address)
            self.services[address] = lambda *_, result=value: result
        events = []
        self.services[0x80110100] = lambda w, a, frame, _: events.append((w, a, frame)) or 0
        for pressed, held, frames, pending in ((0, 0, 3, 0), (0x20, 0, 1, 0), (0x20, 0x80, 1, 0x20)):
            events.clear()
            m.write32(window + 12, 0)
            m.write16(s["g_Input1"], pressed)
            m.write16(s["g_Pad1"], held)
            for frame in range(frames):
                self.assertEqual(events, [])
                self.assertEqual(m.read16(window + 14), frame)
                self.call(s["GuideRunScript"], window)
            self.assertEqual(events, [(window, args, 0)])
            self.assertEqual(m.read16(window + 12), 2)
            self.assertEqual(m.read32(window + 16), pending)
        self.call(s["GuideRunScript"], window)
        self.assertEqual(m.read32(window), 0)
        self.assertEqual(m.read32(window + 8), 0)

    def test_nested_loop_boundaries(self):
        s, m = self.sym, self.mem
        window, script = 0x80100000, 0x80101000
        m.write32(window, script)
        m.write16(window + 4, 5)
        for i, depth in enumerate((1, 1, 0, 2, 2)):
            op = s["GuideCheckLoop"] if depth == 1 else s["GuideRepeatLoop"]
            m.write_bytes(script + 12 * i, struct.pack("<3I", op, depth, 0))
        self.assertEqual(self.call(s["GuideFindBlockEnd"], window, 1), 4)
        self.assertEqual(self.call(s["GuideFindBlockEnd"], window, 2), 3)
        m.write16(window + 12, 4)
        self.assertEqual(self.call(s["GuideRepeatLoop"], window), 0xFFFFFFFF)
        self.assertEqual(m.read16(window + 12), 0)
        m.write16(window + 4, 3)
        self.assertEqual(self.call(s["GuideFindBlockEnd"], window, 1), 0xFFFFFFFE)

    def test_scrolling_list(self):
        s, m = self.sym, self.mem
        view, ops, entries, items, data = range(0x80100000, 0x80105000, 0x1000)
        second = items + 284
        entry = entries + 48
        m.write32(view + 28, ops)
        m.write_bytes(view + 32, struct.pack("<hhhh", 10, 20, 3, 4))
        m.write32(view + 96, entries)
        m.write32(view + 100, items)
        m.write16(view + 104, 2)
        m.write16(view + 182, 5)
        for offset, result in ((60, 2), (64, 1), (68, 7), (96, 40), (100, 24)):
            m.write32(ops + offset, 0x80110000 + offset)
            self.services[0x80110000 + offset] = lambda *_, value=result: value

        def command(op, index=0):
            self.call(s["GuideListCommand"], view, op, index)

        command(-1)
        for slot in (items, second):
            self.assertEqual(m.read32(slot + 276), 0xFFFFFFFF)
        # Keep a visible row in the first slot. Insert into the second slot.
        m.write32(items + 276, 7)
        m.write16(entry, 1)
        m.write16(entry + 4, 22)
        m.write_bytes(entry + 12, struct.pack("<hhhh", -1, 3, 4, -1))
        m.write32(entry + 36, data)
        m.write32(data + 8, 64)
        command(0, 1)
        self.assertEqual(self.calls[-1][0], "GuideInitListItem")
        self.assertEqual(self.calls[-1][1][:2], (second, data + 64))
        self.assertEqual(m.read32(entry + 40), second)
        self.assertEqual(struct.unpack("<III", m.read_bytes(second + 272, 12)), (entry, 8, 2))
        self.assertEqual(struct.unpack("<hhh", m.read_bytes(second + 216, 6)), (22, 93, 48))

        # Expire the first slot, update the second through its entry and draw through the item.
        m.write32(items + 276, 6)
        m.write32(entry + 28, 0x80111000)
        m.write32(second + 240, 0x80112000)
        events = []
        self.services[0x80111000] = lambda a, b, *_: events.append(("update", a, b)) or 0
        self.services[0x80112000] = lambda a, *_: events.append(("draw", a)) or 0
        command(1)
        self.assertEqual(m.read32(items + 276), 0xFFFFFFFF)
        self.assertEqual(m.read16(second + 220), 43)
        command(2)
        self.assertEqual(events, [("update", entry, second), ("draw", second)])
        command(3, 4)
        self.assertEqual(m.read32(second + 276), 8)
        command(3, 5)
        self.assertEqual(m.read32(second + 276), 0xFFFFFFFF)
        command(2)
        self.assertEqual(len(events), 2)

    def test_lighting(self):
        s, m = self.sym, self.mem
        lights = s["g_DirectionalLights"]

        def read_lights():
            return [struct.unpack("<iiiBBBx", m.read_bytes(lights + 16 * i, 16)) for i in range(3)]

        def check_calls():
            self.assertEqual([args[:2] for name, args in self.calls if name == "GuideSetLight"],
                             [(i, lights + 16 * i) for i in range(3)])
            self.calls.clear()

        self.call(s["GuideInitLights"], 0, 150)
        self.assertEqual(read_lights(), [(2, 1, 1, 150, 150, 150), (200, 0, -1, 150, 150, 150),
                                         (-20, 20, 100, 150, 150, 150)])
        check_calls()
        self.call(s["GuideInitLights"], 1, 75)
        self.assertEqual(read_lights(), [(200, 100, 0, 75, 0, 0), (-200, 100, 0, 0, 0, 75),
                                         (0, -200, 0, 0, 75, 0)])
        check_calls()

        preset = 0x80100000
        packed = bytes(range(48))
        m.write_bytes(preset, packed + struct.pack("<hhh", -1, 0, 2048))
        self.call(s["GuideApplyLighting"], preset)
        self.assertEqual(m.read_bytes(lights, 48), packed)
        self.assertEqual(struct.unpack("<iii", m.read_bytes(s["g_Light"], 12)), (-1, 0, 2048))
        self.assertEqual(self.calls[-1][0], "GuideSetAmbient")
        self.assertEqual(self.calls[-1][1][:3], (0xFFFFFFFF, 0, 2048))
        check_calls()

    def test_frame_loop(self):
        s, m = self.sym, self.mem
        self.call(s["GuideInitRenderer"], 12, 0x21000, s["g_RenderBuffer"], 0)
        m.write32(s["g_MaxDepth"], 4095)
        m.write32(s["g_FrameNumber"], 0xFFFFFFFF)
        m.write16(s["g_Sync"], 1)
        for key in ("g_CountdownA", "g_CountdownB"):
            m.write32(s[key], 10)
        readings = iter([10, 20, 259, 10, 20, 520, 10, 20, 1300, 10, 20, 0])
        events = []

        def read_clock(counter, *_):
            self.assertEqual(counter, 0xF2000001)
            return next(readings)

        def update(*_):
            events.append(("update", m.read32(s["g_Buffer"]), m.read32(s["g_TicksA"])))
            return 0

        def draw(*_):
            events.append(("draw", m.read32(s["g_Buffer"]), m.read32(s["g_TicksA"])))
            return 0

        def running(*_):
            return int(m.read32(s["g_FrameNumber"]) < 4)

        self.services[s["GetRCnt"]] = read_clock
        self.services[0x801F8000] = running
        self.services[0x801F8010] = update
        self.services[0x801F8020] = draw
        self.calls.clear()
        self.call(s["GuideFrameLoop"], 512, 240, 0, 0x801F8010, 0x801F8020, 0x801F8000)
        self.assertEqual(events, [(name, buff, tick) for buff, tick in ((1, 0), (0, 0), (1, 0), (0, 2))
                                  for name in ("update", "draw")])
        self.assertEqual(m.read32(s["g_FrameNumber"]), 4)
        self.assertEqual([m.read32(s[key]) for key in ("g_TicksA", "g_TicksB", "g_CountdownA", "g_CountdownB")],
                         [6, 6, 4, 4])

        def arguments(name):
            return [args[0] for service, args in self.calls if service == name]

        base = s["g_RenderBuffer"]
        self.assertEqual(arguments("ClearOTagR"), [base + 0x4000, base] * 2)
        self.assertEqual(arguments("DrawOTag"), [base + 0x7FFC, base + 0x3FFC] * 2)
        self.assertEqual(arguments("PutDrawEnv"), [s["g_Draw"] + i * 92 for i in (0, 1, 0, 1, 0)])
        self.assertEqual(arguments("VSync"), [0] * 4)
        self.assertEqual(arguments("FntPrint"), [])
        self.assertEqual(self.call(s["GuidePacketCursor"]), base + 0x8000)

    def test_pad_repeat_and_mouse(self):
        s, m = self.sym, self.mem
        packet = s["g_PadPackets"]
        # Digital pad holding Up and Cross, mouse holding left with dx=-2 and dy=3.
        m.write_bytes(packet, bytes.fromhex("00 41 ef bf"))
        m.write_bytes(packet + 32, bytes.fromhex("00 12 ff f7 fe 03"))
        self.call(s["GuideEnableRepeat"], 0, 2, 1, 0x1000)
        for i, pressed in enumerate((0x1040, 0, 0, 0x1000, 0, 0x1000)):
            self.call(s["GuidePollInput"])
            self.assertEqual(m.read16(s["g_Input1"]), pressed)
            self.assertEqual(m.read16(s["g_Input2"]), 0)
            self.assertEqual(m.read32(s["g_Mouse2"]), 0x03FE0008)
            self.assertEqual(m.read32(s["g_MouseInput2"]), 0 if i else 0x03FE0008)
        self.call(s["GuideDisableRepeat"], 0)
        m.write8(packet, 1)
        m.write8(packet + 32, 1)
        self.call(s["GuidePollInput"])
        self.assertEqual(m.read16(s["g_Pad1"]), 0)
        self.assertEqual(m.read32(s["g_Mouse2"]), 0)

    def test_debug_controls_on_second_port(self):
        s, m = self.sym, self.mem
        self.call(s["GuideInitRenderer"], 12, 0x21000, s["g_RenderBuffer"], 1)
        self.assertIn("FntOpen", [name for name, _ in self.calls])
        # Holding Select with a fresh Start edge passes the debug wait.
        m.write_bytes(s["g_PadPackets"] + 32, bytes.fromhex("00 41 f6 ff"))
        self.call(s["GuidePollInput"])
        self.assertEqual(m.read16(s["g_Input2"]), 0x0900)
        # Square alone toggles the stats once even if held for both frames.
        m.write_bytes(s["g_PadPackets"] + 32, bytes.fromhex("00 41 ff 7f"))
        samples = iter((18, 30, 265, 22, 38, 290))
        self.services[s["GetRCnt"]] = lambda *_: next(samples)
        self.services[0x801F8000] = lambda *_: int(m.read32(s["g_FrameNumber"]) < 2)
        self.call(s["GuideFrameLoop"], 512, 240, 0, 0, 0, 0x801F8000)
        self.assertEqual(m.read32(s["g_ShowStats"]), 0)
        self.assertNotIn("FntFlush", [name for name, _ in self.calls])
        timing = [args[1:] for name, args in self.calls if name == "FntPrint" and args[0] == s["g_TimingFormat"]]
        self.assertEqual(len(timing), 2)
        # Only the second print has a previous frame's CPU and GPU samples.
        self.assertEqual(timing[1], (18, 30, 265))

    def test_debug_display_uses_first_rectangle_while_offset(self):
        s, m = self.sym, self.mem
        saved = s["g_SavedDisplay"]
        m.write_bytes(saved, struct.pack("<4h12x4h12x", 0, 240, 512, 240, 0, 0, 512, 240))
        for buttons, positions in ((0x8000, [(1020, 240)] * 2),  # left wraps in VRAM
                                   (0x2010, [(1020, 240)] * 2),  # face button blocks movement
                                   (0x0008, [(0, 240), (0, 0)])):  # R1 resets both offsets
            m.write16(s["g_Pad2"], buttons)
            self.calls.clear()
            self.call(s["GuideAdjustDisplay"], s["g_Display"], saved)
            self.assertEqual([args[1:3] for name, args in self.calls if name == "SetDefDispEnv"], positions)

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

    def use_display(self):
        for name in self.display:
            self.services.pop(self.sym[name], None)
        # InitGeom patches the BIOS, and the table behind SquareRoot0 is only accurate to about 1%.
        self.services[self.sym["InitGeom"]] = lambda *_: 0
        self.services[self.sym["SquareRoot0"]] = lambda value, *_: math.isqrt(value)

    def write_matrix(self, address, rotation, translation=(0, 0, 0)):
        self.mem.write_bytes(address, struct.pack("<9h2x3i", *rotation, *translation))

    def read_matrix(self, address):
        values = struct.unpack("<9h2x3i", self.mem.read_bytes(address, 32))
        return values[:9], values[9:]

    def test_border_packet(self):
        s, m = self.sym, self.mem
        self.use_display()
        border, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write_bytes(s["g_DrawOffset"], struct.pack("<2h", 256, 120))

        def draw(attribute, depth):
            m.write_bytes(tags, struct.pack("<4I", *(0x05000000 | 0x123450 + i for i in range(4))))
            m.write_bytes(border, struct.pack("<I2h2H4B", attribute, -200, 10, 64, 32, 1, 2, 3, 0))
            m.write32(s["g_PacketCursor"], packet)
            m.write_bytes(packet, bytes(20))
            self.call(s["GuideDrawBorder"], border, table, depth)
            return m.read32(s["g_PacketCursor"])

        # Subtractive blending (2) and 8-bit texture depth (1) share the draw mode word.
        self.assertEqual(draw(0x61000000, 5), packet + 20)
        self.assertEqual(struct.unpack("<2I4B2h2H", m.read_bytes(packet, 20)),
                         (0x04123453, 0xE1000200 | 2 << 5 | 1 << 7, 1, 2, 3, 0x62, 56, 130, 64, 32))
        self.assertEqual(m.read32(tags + 12), packet & 0xFFFFFF)
        self.assertEqual(m.read32(tags), 0x05123450)
        self.assertEqual(self.calls, [])
        draw(0, 2)
        self.assertEqual(m.read8(packet + 11), 0x60)
        self.assertEqual(m.read32(tags), packet & 0xFFFFFF)
        # Bit 31 hides the box and leaves the table and the packet buffer alone.
        self.assertEqual(draw(0x80000000, 2), packet)
        self.assertEqual(m.read32(tags), 0x05123450)
        # A depth in front of the table is reported but still linked.
        draw(0, 1)
        self.assertEqual([name for name, _ in self.calls], ["printf"])
        self.assertEqual(m.read32(tags - 4), packet & 0xFFFFFF)

    def test_display_setup(self):
        s, m = self.sym, self.mem
        self.use_display()
        env, disp = s["g_DrawEnvironment"], s["g_ActiveDisplay"]
        for video in (0, 1):
            self.services[s["GetVideoMode"]] = lambda *_, v=video: v
            m.write_bytes(disp, bytes(20))
            m.write16(s["g_ActiveBuffer"], 1)
            self.calls.clear()
            self.call(s["GuideInitGraphics"], 512, 240, 0x35, 1, 0)
            self.assertEqual(self.calls[0][0], "ResetGraph")
            self.assertEqual(self.calls[0][1][0], 3)
            self.assertEqual(struct.unpack("<8h", m.read_bytes(disp, 16)), (0, 0, 512, 240, 0, 24 * video, 0, 0))
            self.assertEqual((m.read8(disp + 16), m.read8(disp + 17), m.read8(disp + 18)), (1, 0, video))
            self.assertEqual(m.read16(s["g_ActiveBuffer"]), 0)
            self.assertEqual(m.read16(s["g_ProjectionOffset"]), 4)
            self.assertEqual(struct.unpack("<4h", m.read_bytes(env, 8)), (0, 0, 512, 240))
        self.assertEqual(self.read_matrix(s["g_IdentityMatrix"]), (IDENTITY, (0, 0, 0)))
        # 512 x 240 pixels on a 4:3 screen.
        self.assertEqual(self.read_matrix(s["g_ScreenMatrix"])[0], (4096, 0, 0, 0, 2560, 0, 0, 0, 4096))
        self.assertEqual(self.read_matrix(s["g_LightMatrix"]), ((0,) * 9, (0, 0, 0)))
        self.assertEqual(m.read32(s["g_FrameNumber"]), 1)
        for packet in (s["g_ClearPackets"], s["g_ClearPackets"] + 16):
            self.assertEqual((m.read8(packet + 3), m.read8(packet + 7)), (3, 2))
        self.calls.clear()
        self.call(s["GsInitGraph2"], 320, 224, 0, 0, 1)
        self.assertEqual(struct.unpack("<4h", m.read_bytes(disp, 8)), (0, 0, 320, 224))
        self.assertEqual(self.read_matrix(s["g_ScreenMatrix"])[0][4], 224 * 16384 // 320 // 3)
        self.assertEqual(self.calls, [])

    def test_clear_packet(self):
        s, m = self.sym, self.mem
        self.use_display()
        table, tag, packets = 0x80100000, 0x80100100, s["g_ClearPackets"]
        m.write32(table + 16, tag)
        m.write32(s["g_ScreenWidth"], 320)
        m.write32(s["g_ScreenHeight"], 240)
        m.write_bytes(s["g_DisplayX"], struct.pack("<2h", 8, 16))
        m.write_bytes(s["g_DisplayY"], struct.pack("<2h", 0, 256))
        for buffer, rgb24, width in ((0, 0, 320), (1, 1, 480)):
            packet = packets + buffer * 16
            m.write_bytes(packet, struct.pack("<I4B8x", 0x03000000, 0, 0, 0, 2))
            m.write32(tag, 0xFFFFFF)
            m.write16(s["g_ActiveBuffer"], buffer)
            m.write8(s["g_ActiveDisplay"] + 17, rgb24)
            self.call(s["GsSortClear"], 10, 20, 30, table)
            self.assertEqual(struct.unpack("<I4B4h", m.read_bytes(packet, 16)),
                             (0x03FFFFFF, 10, 20, 30, 2, (8, 16)[buffer], (0, 256)[buffer], width, 240))
            self.assertEqual(m.read32(tag), packet & 0xFFFFFF)
            self.assertEqual(self.call(s["GsGetActiveBuff"]), buffer)

    def test_draw_offset_and_clip(self):
        s, m = self.sym, self.mem
        self.use_display()
        env = s["g_DrawEnvironment"]
        m.write_bytes(s["g_ScreenCenter"], struct.pack("<2h", 256, 120))
        m.write_bytes(s["g_DisplayX"], struct.pack("<2h", 0, 32))
        m.write_bytes(s["g_DisplayY"], struct.pack("<2h", 0, 240))
        m.write_bytes(s["g_ClipArea"], struct.pack("<4h", 4, 6, 100, 80))
        for buffer in (0, 1):
            x, y = (0, 32)[buffer], (0, 240)[buffer]
            m.write16(s["g_ActiveBuffer"], buffer)
            m.write16(s["g_ProjectionOffset"], 4)
            m.write32(s["g_DrawOffset"], 0x12345678)
            self.calls.clear()
            self.call(s["GsSetDrawBuffOffset"])
            self.assertEqual(struct.unpack("<2h", m.read_bytes(env + 8, 4)), (256 + x, 120 + y))
            self.assertEqual(m.read32(s["g_DrawOffset"]), 0)
            self.assertEqual([(name, args[0]) for name, args in self.calls], [("PutDrawEnv", env)])
            # With the offset in the geometry engine, the other buffer's position applies.
            m.write16(s["g_ProjectionOffset"], 0)
            self.calls.clear()
            self.call(s["GsSetDrawBuffOffset"])
            other = (256 + 32 - x, 120 + 240 - y)
            self.assertEqual([(name, args[:2]) for name, args in self.calls], [("SetGeomOffset", other)])
            self.assertEqual(struct.unpack("<2h", m.read_bytes(s["g_DrawOffset"], 4)), other)
            self.call(s["GsSetDrawBuffClip"])
            self.assertEqual(struct.unpack("<4h", m.read_bytes(env, 8)), (4 + x, 6 + y, 100, 80))

    def test_matrix_products(self):
        s, m = self.sym, self.mem
        self.use_display()
        left, right, result = 0x80100000, 0x80100100, 0x80100200
        turn = (0, -4096, 0, 4096, 0, 0, 0, 0, 4096)  # a quarter turn around z
        scale = (2048, 0, 0, 0, 4096, 0, 0, 0, 4096)
        product = ((0, -4096, 0, 2048, 0, 0, 0, 0, 4096), (100 - 20, 200 + 10, 300 + 30))
        for name, target, args in (("GsMulCoord0", result, (left, right, result)),
                                   ("GsMulCoord2", right, (left, right)), ("GsMulCoord3", left, (left, right))):
            self.write_matrix(left, turn, (100, 200, 300))
            self.write_matrix(right, scale, (10, 20, 30))
            self.call(s[name], *args)
            self.assertEqual(self.read_matrix(target), product, name)

    def test_coordinate_nodes(self):
        s, m = self.sym, self.mem
        self.use_display()
        parent, node, param = 0x80100000, 0x80100100, 0x80100200
        self.write_matrix(s["g_IdentityMatrix"], IDENTITY)
        for link, child in ((parent, node), (0, 0), (1, 0)):
            m.write_bytes(parent, bytes(80))
            m.write_bytes(node, b"\x7f" * 80)
            self.call(s["GsInitCoordinate2"], link, node)
            self.assertEqual(self.read_matrix(node + 4), (IDENTITY, (0, 0, 0)))
            self.assertEqual((m.read32(node), m.read32(node + 72)), (0, link))
            self.assertEqual(m.read32(parent + 76), child)
        m.write_bytes(param, b"\x7f" * 40)
        self.call(s["GsInitCoord2param"], param)
        self.assertEqual(struct.unpack("<3i4x3h2x3i", m.read_bytes(param, 36)), (4096,) * 3 + (0,) * 6)

    def test_lights(self):
        s, m = self.sym, self.mem
        self.use_display()
        light = 0x80100000
        uploads = []
        self.services[s["SetColorMatrix"]] = lambda ptr, *_: uploads.append(self.read_matrix(ptr)[0]) or 0
        directions, colors = [0] * 9, [0] * 9
        for i, vector in enumerate(((0, 0, 100), (3, 0, -4), (0, -7, 0))):
            m.write_bytes(light, struct.pack("<3i4B", *vector, 255, 0, 51 * i, 0))
            self.assertEqual(self.call(s["GuideSetLight"], i, light), 0)
            length = int(sum(v * v for v in vector) ** 0.5)
            directions[i * 3:i * 3 + 3] = [int(-v * 4096 / length) for v in vector]
            colors[i::3] = [4096, 0, 51 * i * 4096 // 255]
            self.assertEqual(self.read_matrix(s["g_LightMatrix"])[0], tuple(directions))
            self.assertEqual(self.read_matrix(s["g_LightColorMatrix"])[0], tuple(colors))
            self.assertEqual(uploads[-1], tuple(colors))
        # A light without a direction changes nothing.
        m.write_bytes(light, bytes(16))
        self.assertEqual(self.call(s["GuideSetLight"], 0, light), 0xFFFFFFFF)
        self.assertEqual(len(uploads), 3)
        self.assertEqual(self.read_matrix(s["g_LightMatrix"])[0], tuple(directions))
        for mode, expected in ((3, 3), (4, 3), (0, 0), (0xFFFFFFFF, 0), (1, 1)):
            self.call(s["GuideSetLightMode"], mode)
            self.assertEqual(m.read32(s["g_LightMode"]), expected)
        self.assertEqual([args[1] for name, args in self.calls if name == "printf"], [4, 0xFFFFFFFF])

    def test_model_offsets_map_once(self):
        s, m = self.sym, self.mem
        self.use_display()
        model = 0x80100000
        objects = [(56 + i, 3, 80 + i, 4, 104 + i, 5, 0) for i in range(2)]
        m.write_bytes(model, struct.pack("<2I", 0, 2) + b"".join(struct.pack("<6Ii", *o) for o in objects))
        base = model + 8
        mapped = [(a + base, b, c + base, d, e + base, f, g) for a, b, c, d, e, f, g in objects]
        for _ in range(2):
            self.call(s["GsMapModelingData"], model)
            self.assertEqual(m.read32(model), 1)
            self.assertEqual(list(struct.iter_unpack("<6Ii", m.read_bytes(base, 56))), mapped)

    def test_view(self):
        s, m = self.sym, self.mem
        self.use_display()
        view, parent = 0x80100000, 0x80100100
        turns = []

        def scale(src, dst, *_):
            m.write_bytes(dst, m.read_bytes(src, 32))
            return 0

        def axis(matrix, sine, cosine, name, *_):
            sine, cosine = (v - (1 << 32) if v >> 31 else v for v in (sine, cosine))
            turns.append((chr(name), sine, cosine))
            self.write_matrix(matrix, {"x": (4096, 0, 0, 0, cosine, -sine, 0, sine, cosine),
                                       "y": (cosine, 0, sine, 0, 4096, 0, -sine, 0, cosine)}[chr(name)])
            return 0

        self.services[s["GuideScaleView"]] = scale
        self.services[s["GuideAxisMatrix"]] = axis
        self.services[s["GuideNodeToWorld"]] = lambda node, matrix, *_: (
            self.assertEqual(node, parent), self.write_matrix(matrix, IDENTITY, (10, 20, 30))) and 0
        self.write_matrix(s["g_ScreenMatrix"], IDENTITY)

        def look(eye, target, node=0):
            turns.clear()
            m.write_bytes(view, struct.pack("<7iI", *eye, *target, 0, node))
            return self.call(s["GuideSetView"], view)

        self.assertEqual(look((0, 0, -500), (0, 0, 0)), 0)
        self.assertEqual(turns, [("x", 0, 4096), ("y", 0, 4096)])
        self.assertEqual(self.read_matrix(s["g_ViewMatrix"]), (IDENTITY, (0, 0, 500)))
        self.assertEqual(self.read_matrix(s["g_ViewMatrixCopy"]), (IDENTITY, (0, 0, 500)))
        # The parent's position moves the eye.
        self.assertEqual(look((0, 0, -500), (0, 0, 0), parent), 0)
        self.assertEqual(self.read_matrix(s["g_ViewMatrix"]), (IDENTITY, (-10, -20, 470)))
        # Looking along x turns the target onto the z axis.
        self.assertEqual(look((-300, 0, 0), (0, 0, 0)), 0)
        self.assertEqual(turns, [("x", 0, 4096), ("y", -4096, 0)])
        self.assertEqual(self.read_matrix(s["g_ViewMatrix"])[1], (0, 0, 300))
        # Straight down there is no heading, so only one turn applies.
        self.assertEqual(look((0, -200, 0), (0, 0, 0)), 0)
        self.assertEqual(turns, [("x", 4096, 0)])
        self.assertEqual(self.read_matrix(s["g_ViewMatrix"])[1], (0, 0, 200))
        self.assertEqual(look((5, 6, 7), (5, 6, 7)), 1)
        self.assertEqual(turns, [])


if __name__ == "__main__":
    unittest.main()
