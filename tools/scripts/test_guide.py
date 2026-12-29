"""Run the linked Guide startup, file index and page transitions in R3000 memory."""

import struct
import unittest

from extra_discs import images, verify
from ff7_lzss import expand
from guide_assets import chunks, members, monster_tables
from ps1_test import LinkedGame
from retail import ROOT, header, read_directory, read_extent


class Guide(LinkedGame):
    @classmethod
    def setUpClass(cls):
        path = images(ROOT / "disc")["GUIDE", 4]
        linked = {}
        cls.sym, cls.functions, cls.entries = verify("GUIDE", path, linked=linked)
        with path.open("rb") as f:
            boot, entries = read_directory(f)
            exe = read_extent(f, *entries[boot])
            cls.resources = {k: read_extent(f, *entries[k]) for k in ("FF_SYS.LPK", "TEXT/MLIST.LPK")}
        base, _, cls.gp = header(exe)
        # Use the linked code and data, retaining the disc image for the remaining ranges.
        image = bytearray(exe[0x800:])
        for address, data in linked.items():
            offset = address - base
            image[offset:offset + len(data)] = data
        cls.images = {base: image}

    def setUp(self):
        super().setUp()
        self.calls = []
        for name, addr in self.sym.items():
            if name.startswith("Guide") and name not in self.functions:
                self.services[addr] = lambda *args, n=name: self.calls.append((n, args)) or 0
        for name in ("EnterCriticalSection", "ExitCriticalSection", "ChangeClearPAD", "BiosInitPad",
                     "BiosPadInit", "BiosStartPad", "BiosStopPad", "CdSearchFile", "ResetCallback", "printf", "SetGeomOffset", "SetGeomScreen",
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

    def test_texture_packet(self):
        # The packet constructors and the list insertion come from different
        # parts of libgpu. Inserting a primitive preserves its length byte.
        s, m = self.sym, self.mem
        ot, quad = 0x80100000, 0x80100100
        m.write32(ot, 0x00FFFFFF)
        m.write_bytes(quad, bytes(40))
        self.call(s["SetPolyFT4"], quad)
        self.assertEqual(m.read8(quad + 7), 0x2C)
        self.call(s["SetSemiTrans"], quad, 1)
        self.call(s["SetShadeTex"], quad, 1)
        self.assertEqual(m.read8(quad + 7), 0x2F)
        self.call(s["AddPrim"], ot, quad)
        self.assertEqual(m.read32(ot), quad & 0xFFFFFF)
        self.assertEqual(m.read32(quad), 0x09FFFFFF)
        self.assertEqual(self.call(s["GetClut"], 576, 128), (128 << 6) | 36)

    def test_cd_reset_retries(self):
        attempts = []
        self.services[self.sym["CdReset"]] = lambda mode, *_: attempts.append(mode) or 0
        self.assertEqual(self.call(self.sym["CdInit"]), 0)
        self.assertEqual(attempts, [1] * 5)
        self.assertEqual([name for name, _ in self.calls], ["printf"])

    def test_pad_driver(self):
        s, m = self.sym, self.mem
        self.call(s["GuideInitPad"])
        self.assertEqual(self.call(s["GuideWaitForPadInit"]), 0)
        self.assertEqual(self.call(s["GuideGetPadActive"]), 1)
        self.assertEqual([name for name, _ in self.calls], [
            "printf", "EnterCriticalSection", "GuidePatchPadDriver", "ExitCriticalSection",
            "ChangeClearPAD", "GuideInstallPadHandler", "BiosInitPad", "BiosStartPad",
            "ChangeClearPAD", "GuideEnablePadIrq"])
        packets = s["g_PadPackets"]
        self.assertEqual(self.calls[6][1], (packets, 32, packets + 32, 32))
        self.call(s["GuideStopPads"])
        self.assertEqual([name for name, _ in self.calls[-3:]],
                         ["GuideDisablePadIrq", "BiosStopPad", "GuideRemovePadHandler"])
        # The stop routine does not clear the flag.
        self.assertEqual(m.read32(s["g_PadActive"]), 1)
        self.call(s["GuideSetPadActive"], 0)
        self.assertEqual(self.call(s["GuideGetPadActive"]), 0)

    def test_startup(self):
        s, m = self.sym, self.mem
        # GuideRun passes a null stop callback. Check the loop separately with a bounded run.
        self.services[s["GuideFrameLoop"]] = lambda *args: self.calls.append(("GuideFrameLoop", args)) or 0
        self.services[s["CdReset"]] = lambda *a: self.calls.append(("CdReset", a)) or 1
        self.call(s["GuideMain"])
        events = [name for name, _ in self.calls]
        self.assertLess(events.index("CdReset"), events.index("BiosInitPad"))
        self.assertLess(events.index("BiosStartPad"), events.index("CdSearchFile"))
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

    def make_page(self, index, flags, width=512, **fields):
        """Write a page without entries. Its callbacks log the letter of the page."""
        page = 0x80100000 + index * 0x100
        offsets = {"links": 16, "update": 36, "accept": 40, "cancel": 44, "chord": 48, "draw": 52, "leave": 56,
                   "forward": 60, "back": 64, "back_close": 84, "back_open": 88, "voice": 104}
        self.mem.write_bytes(page, bytes(116))
        self.mem.write32(page + 24, flags)
        self.mem.write16(page + 92, width)
        self.mem.write16(page + 94, 240)
        for name, value in fields.items():
            self.mem.write32(page + offsets[name], value)
        for name in ("update", "draw", "leave"):
            self.mem.write32(page + offsets[name], self.hook(f"{name} {'ABCD'[index]}"))
        return page

    def hook(self, name, result=0):
        address = 0x80700000 + 16 * len(self.services)
        self.services[address] = lambda *args: self.calls.append((name, args)) or result
        return address

    def start_pages(self, current):
        s, m = self.sym, self.mem
        for name in ("GsSortFastSprite", "GsGetActiveBuff", "MoveImage", "StoreImage", "LoadImage",
                     "GuideLoadPage", "GuideDrawVoice"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        m.write32(s["g_GuideConfig"], 0x80101000)
        m.write_bytes(0x80101000, bytes(32))
        m.write32(0x80101000 + 16, 0x80110000)
        m.write32(s["g_CurrentPage"], current)
        m.write32(s["g_RequestedPage"], current)
        m.write32(s["g_Buffer"], 1)
        m.write32(s["g_SettleFrames"], 3)
        m.write16(s["g_ButtonChord"], 0xFFFF)

    def names(self, *wanted):
        return [name for name, _ in self.calls if name.startswith(wanted)]

    def test_page_history(self):
        s, m = self.sym, self.mem
        a, b = self.make_page(0, 0), self.make_page(1, 0)
        self.start_pages(a)
        m.write16(s["g_PageFlags"], 5)
        self.call(s["GuideRequestPage"], b)
        self.call(s["GuideUpdate"], 0)  # an inactive update keeps the request
        self.assertEqual(m.read32(s["g_CurrentPage"]), a)
        self.calls.clear()
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(self.names("update", "leave"), ["update A", "leave A", "update B", "update B"])
        self.assertEqual([args[:2] for name, args in self.calls if name == "GuideLoadPage"],
                         [(b, 0xFFFFFFFF), (b, 0)])
        self.assertEqual([m.read32(s[n]) for n in ("g_CurrentPage", "g_PreviousPage", "g_PageCounter", "g_PageTimer",
                                                   "g_PageChange")], [b, a, 1, 0, 0])
        self.assertEqual(m.read32(s["g_PageHistory"]), a)
        self.assertEqual(m.read16(a + 108), 5)
        self.assertEqual(m.read16(s["g_PageFlags"]), 0)
        self.assertEqual(m.read16(b + 112), 1)

        self.call(s["GuideGoBack"])
        self.call(s["GuideUpdate"], 1)
        self.assertEqual([m.read32(s[n]) for n in ("g_CurrentPage", "g_PreviousPage", "g_PageCounter", "g_PageTimer",
                                                   "g_BackRequest")], [a, b, 0, 1, 0])
        self.assertEqual(m.read16(s["g_PageFlags"]), 5)
        self.assertEqual(m.read16(a + 112), 0)

    def test_page_back_to_target(self):
        s, m = self.sym, self.mem
        a, b, c, d = (self.make_page(i, flags) for i, flags in enumerate((0, 0x40, 0, 0)))
        self.start_pages(d)
        m.write_bytes(s["g_PageHistory"], struct.pack("<III", a, b, c))
        m.write32(s["g_PageCounter"], 3)
        self.call(s["GuideGoBackToTarget"])
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(m.read32(s["g_CurrentPage"]), b)
        self.assertEqual(m.read32(s["g_PageCounter"]), 1)
        # A page with flag 8 has no way back.
        m.write32(b + 24, 0x48)
        self.call(s["GuideGoBack"])
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(m.read32(s["g_CurrentPage"]), b)
        self.assertEqual(m.read32(s["g_BackRequest"]), 0)

    def test_page_accept(self):
        s, m = self.sym, self.mem
        links = 0x80102000
        b = self.make_page(1, 0)
        a = self.make_page(0, 0, links=links, accept=self.hook("accept", 1))
        m.write_bytes(links, struct.pack("<II", 0, b))
        self.start_pages(a)
        m.write16(s["g_Input1"], 0x20)
        self.call(s["GuideUpdate"], 1)  # entry 0 has no link
        self.assertEqual(self.names("accept"), ["accept"])
        self.assertIn(("GuideLoadPage", (a, 1)), [(name, args[:2]) for name, args in self.calls])
        self.assertEqual(m.read16(s["g_Input1"]), 0)
        self.assertEqual(m.read32(s["g_CurrentPage"]), a)
        m.write32(a + 40, 0)
        m.write16(s["g_PageFlags"], 1)
        m.write16(s["g_Input1"], 0x20)
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(m.read32(s["g_CurrentPage"]), b)
        # The first two updates of a new page drop its input. One ran with the change.
        for expected in (0, 0x100):
            m.write16(s["g_Input1"], 0x100)
            self.call(s["GuideUpdate"], 1)
            self.assertEqual(m.read16(s["g_Input1"]), expected)

    def test_overlays_draw_from_the_page_below(self):
        s, m = self.sym, self.mem
        a, b, c, d = (self.make_page(i, flags) for i, flags in enumerate((0, 1, 0x20, 0x20)))
        self.start_pages(d)
        m.write_bytes(s["g_PageHistory"], struct.pack("<III", a, b, c))
        m.write32(s["g_PageCounter"], 3)
        self.call(s["GuideDraw"], d, 1)
        self.assertEqual(self.names("draw"), ["draw B", "draw C", "draw D"])
        self.assertEqual([args[0] for name, args in self.calls if name == "GsSortFastSprite"],
                         [s["g_BackgroundSprites"] + 36 * i for i in range(4)])
        self.assertEqual(self.names("GuideDrawVoice"), ["GuideDrawVoice"])
        self.calls.clear()
        self.call(s["GuideDraw"], d, 0)
        self.assertEqual(self.names("draw", "GuideDrawVoice"), ["draw D"])

    def test_page_transition(self):
        s, m = self.sym, self.mem
        ops, link = 0x80103000, 0x80104000
        m.write_bytes(ops, struct.pack("<6I", *(self.hook(f"op {n}") for n in (
            "start", "update", "draw", "running", "before", "after"))))
        m.write_bytes(link, struct.pack("<7I", ops, 1, 2, 3, 4, 0, 0))
        a, b = self.make_page(0, 0, forward=link), self.make_page(1, 0)
        self.start_pages(a)
        self.services[s["GuideFrameLoop"]] = lambda *args: self.calls.append(("op loop", args)) or 0
        m.write_bytes(0x80110000, bytes(512 * 240))
        self.call(s["GuideRequestPage"], b)
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(self.names("op"), ["op before", "op start", "op loop", "op after"])
        self.assertEqual(next(args[:4] for name, args in self.calls if name == "op start"), (1, 2, 3, 4))
        self.assertEqual(self.names("StoreImage", "LoadImage"), ["StoreImage", "LoadImage"] * 4)
        self.assertEqual(m.read_bytes(0x80110000, 512 * 240), b"\0\x80" * (512 * 120))
        self.assertEqual(m.read32(s["g_Buffer"]), 1)

    def test_page_wipes(self):
        s, m = self.sym, self.mem
        close, opening, link = 0x80103000, 0x80103100, 0x80104000
        for wipe, name in ((close, "close"), (opening, "open")):
            m.write_bytes(wipe, struct.pack("<3I", *(self.hook(f"{name} {n}") for n in ("run", "begin", "end"))))
        m.write_bytes(link, struct.pack("<7I", 0, 0, 0, 0, 0, close, opening))
        a, b = self.make_page(0, 0, forward=link), self.make_page(1, 0, width=640)
        self.start_pages(a)
        self.call(s["GuideRequestPage"], b)
        self.call(s["GuideUpdate"], 1)
        self.assertEqual(self.names("close", "open", "GuideLoadPage"),
                         ["close begin", "close run", "close end", "GuideLoadPage",
                          "open begin", "open run", "open end", "GuideLoadPage"])
        self.assertEqual(m.read32(s["g_Buffer"]), 0)
        # Without a table the selection clears both halves. A page's own choice stays.
        m.write32(a + 60, 0)
        self.call(s["GuideSelectWipes"])
        self.assertEqual((m.read32(s["g_CloseWipe"]), m.read32(s["g_OpenWipe"])), (0, 0))
        self.call(s["GuideSetWipes"], close, opening)
        self.call(s["GuideSelectWipes"])
        self.assertEqual((m.read32(s["g_CloseWipe"]), m.read32(s["g_OpenWipe"])), (close, opening))

    def test_measure_text(self):
        s, m = self.sym, self.mem
        for text, size in (("", (0, 1)), ("AB\nABCD\nA", (4, 3)), ("ア1漢字", (7, 1)), ("A\n", (1, 2))):
            m.write_bytes(0x80100000, text.encode("shift_jis") + b"\0")
            self.call(s["GuideMeasureText"], 0x80100000, 0x80100100, 0x80100104)
            self.assertEqual((m.read32(0x80100100), m.read32(0x80100104)), size)

    def test_put_text(self):
        s, m = self.sym, self.mem
        images = []
        self.services[s["LoadImage"]] = lambda rect, data, *_: images.append(
            (struct.unpack("<4h", m.read_bytes(rect, 8)), m.read_bytes(data, 128))) or 0
        m.write32(s["g_DigitIcons"], 0x80110000)
        m.write_bytes(0x80110000 + 3 * 128, b"\xff" * 128)
        m.write_bytes(0x80100000, b"A\n@3__A\0")
        self.call(s["GuidePutText"], 100, 50, 14, 1, 0x80100000)
        self.assertEqual([rect for rect, _ in images], [
            (100, 50, 2, 16), (100, 66, 4, 16), (104, 66, 2, 16), (104, 66, 2, 16), (108, 66, 2, 16)])
        self.assertEqual(images[1][1], b"\xee" * 128)
        self.assertEqual(images[2][1][:64], b"\x11" * 64)
        glyph = m.read_bytes(s["g_AsciiFont"] + 33 * 16, 15)
        pixels = [14 if row >> bit & 1 else 1 for row in glyph for bit in range(7, -1, -1)] + [1] * 8
        self.assertEqual(images[0][1][:64], bytes(pixels[i] | pixels[i + 1] << 4 for i in range(0, 128, 2)))

    def test_load_page_image(self):
        s, m = self.sym, self.mem
        image, archive, tim = 0x80100000, 0x80101000, 0x80110000
        images, unpacked = [], []
        self.services[s["GuideUnpack"]] = lambda *args: unpacked.append(args[:3]) or 0
        self.services[s["LoadImage"]] = lambda rect, data, *_: images.append(
            struct.unpack("<4h", m.read_bytes(rect, 8))) or 0
        m.write_bytes(archive, struct.pack("<4I", 16, 100, 0x40, 200))
        m.write_bytes(tim, struct.pack("<IIIHHHH", 0x10, 9, 12 + 512, 0, 490, 256, 1) + bytes(512)
                      + struct.pack("<IHHHH", 12 + 8, 320, 5, 2, 2) + bytes(8))
        for pixels, clut, expected in (((-1, 0), (-1, 0), [(320, 5, 2, 2), (0, 490, 256, 1), (0, 491, 256, 1)]),
                                       ((512, 7), (0, 480), [(512, 7, 2, 2), (0, 480, 256, 1), (0, 481, 256, 1)])):
            images.clear()
            m.write_bytes(image, struct.pack("<hhII4h", 1, 6, archive, tim, *pixels, *clut))
            self.call(s["GuideLoadPageImage"], image)
            self.assertEqual(images, expected)
            self.assertEqual(unpacked[-1], (200, archive + 0x40, tim))
            self.assertEqual(struct.unpack("<2h", m.read_bytes(image + 16, 4)), expected[1][:2])

    def test_overlay_entries_follow_the_page_below(self):
        s, m = self.sym, self.mem
        a, b = self.make_page(0, 1), self.make_page(1, 0x20)
        entries, workspace = 0x80102000, 0x80120000
        self.start_pages(a)
        del self.services[s["GuideLoadPage"]]
        m.write32(0x80101000 + 12, workspace)
        m.write32(s["g_PageHistory"], a)
        m.write32(s["g_PageCounter"], 1)
        m.write16(a + 4, 3)
        m.write32(b, entries)
        m.write16(b + 4, 1)
        m.write32(b + 32, self.hook("enter"))
        item = workspace + 3 * 272
        m.write_bytes(entries, struct.pack("<12h6I", 1, 0, 9, 0, 0, 0, -1, 10, 20, -1, 0, 0, 0, 0, 0, 0, 0, 0))
        m.write32(entries + 24, self.hook("init"))
        m.write32(entries + 36, 0x80103000)
        m.write_bytes(0x80103000, struct.pack("<4I", 0, 0, 0x80, 0))
        self.services[s["GuideInitListItem"]] = lambda *args: self.calls.append(("item", args)) or 0
        self.call(s["GuideLoadPage"], b, 1)
        logged = {name: args for name, args in self.calls}
        self.assertEqual(logged["item"][:2], (item, 0x80103080))
        self.assertEqual(logged["init"][:2], (entries, item))
        self.assertEqual(logged["enter"][:2], (b, 1))
        self.assertEqual([m.read16(item + 216 + i) for i in (0, 2, 4)], [9, 10, 20])
        # The page below prepares four background strips of 128 pixels.
        m.write16(a + 4, 0)
        self.call(s["GuideLoadPage"], a, 0)
        self.assertEqual([m.read16(s["g_BackgroundSprites"] + 36 * i + 12) for i in range(4)], [8, 9, 10, 11])

    def test_caption(self):
        s, m = self.sym, self.mem
        for name in ("SsSetSerialAttr", "SsSetSerialVol", "CdSync", "CdControlB"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        m.write32(s["g_CaptionSprites"], 1)
        m.write32(s["g_VoiceFadeIn"], 16)
        m.write32(s["g_VoiceFadeOut"], 32)
        m.write32(s["g_VoiceEnd"], 148)
        m.write32(s["g_VoiceState"], 1)
        for left, scale, phase in ((148, 0, 0xFFFFFFFF), (140, 2048, 0xFFFFFFFF), (100, 4096, 0), (8, 1024, 1)):
            m.write32(s["g_CountdownA"], left)
            self.call(s["GuideScaleCaption"])
            self.assertEqual([m.read16(s["g_VoiceSprites"] + i) for i in (28, 30)], [scale, scale])
            self.assertEqual(self.call(s["GuideCaptionPhase"]), phase)
        self.assertEqual(self.calls, [])
        m.write32(s["g_CountdownA"], 0xFFFFFFFF)  # the countdown went below zero
        self.call(s["GuideScaleCaption"])
        self.assertEqual(self.names("Ss", "Cd"), ["SsSetSerialAttr", "SsSetSerialVol", "CdSync", "CdControlB", "CdSync"])
        self.assertEqual(self.call(s["GuideVoiceState"]), 0)


if __name__ == "__main__":
    unittest.main()
