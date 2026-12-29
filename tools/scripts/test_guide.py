"""Run the linked Guide startup, file index and page transitions in R3000 memory."""

import json
import math
import re
import struct
import unittest

from extra_discs import guide_layout, images, verify
from ff7_lzss import expand
from guide_assets import chunks, members, monster_tables
from guide_hasm import check_pad_patch, check_startup, signs, words_at
from ps1_test import GTE, LinkedGame
from retail import ROOT, header, read_directory, read_extent
from retail_match import object_code
from verify_nonmatching_equiv import R3000


DISPLAY_UNITS = ("display", "display_background", "display_fast", "display_matrix", "display_missing",
                 "display_nodes", "display_prims", "display_scene", "display_sprite", "display_view")
IDENTITY = (4096, 0, 0, 0, 4096, 0, 0, 0, 4096)


class GuideLayout(unittest.TestCase):
    def setUp(self):
        self.plan = {
            "text_layout": {"start": "0x1000", "end": "0x1034", "ps_records": {"sdk": [9, "0x37aeda"]},
                            "reviewed_zero_fill": {"0x1028": 4}},
            "units": {"sdk": {"addresses": {".text": "0x1000"}, "size": 8}},
            "hasm": {"DecDCTvlcSize": {"start": "0x1014", "size": 8},
                     "Pending": {"start": "0x101c", "size": 12}},
        }
        self.image = bytearray(52)
        struct.pack_into("<2sBBII", self.image, 8, b"Ps", 9, 12, 0x37AEDA, 0xFFFFFF)
        # A pending return, its delay slot and a word of reviewed zero fill.
        struct.pack_into("<I", self.image, 32, 0x03E00008)
        self.linked = {0x1000: bytes(8), 0x102C: bytes(4)}

    def layout(self):
        return guide_layout(self.plan, self.image, 0x1000, self.linked, {"DecDCTvlcSize": 8})

    def test_fill_excludes_delay_slots(self):
        self.assertEqual(self.layout(), (12, 8, 12))
        self.image[48] = 1
        with self.assertRaisesRegex(ValueError, "unmapped Guide text at 0x1030"):
            self.layout()
        self.plan["text_layout"]["reviewed_zero_fill"] = {"0x1024": 8}
        with self.assertRaisesRegex(ValueError, "delay slot"):
            self.layout()

    def test_missing_code_next_to_pending_assembly(self):
        self.plan["hasm"]["Pending"] = {"start": "0x1020", "size": 8}
        self.image[28] = 1
        with self.assertRaisesRegex(ValueError, "unmapped Guide text at 0x101c"):
            self.layout()

    def test_records_and_explicit_fill_are_checked(self):
        for offset in (8, 10, 11, 12, 16, 40):
            with self.subTest(offset=offset):
                self.image[offset] ^= 1
                with self.assertRaisesRegex(ValueError, "text data differs"):
                    self.layout()
                self.image[offset] ^= 1
        self.linked[0x1028] = bytes(4)
        with self.assertRaisesRegex(ValueError, "overlap"):
            self.layout()


class Guide(LinkedGame):
    @classmethod
    def setUpClass(cls):
        path = images(ROOT / "disc")["GUIDE", 4]
        linked = {}
        cls.sym, cls.functions, cls.entries = verify("GUIDE", path, linked=linked)
        with path.open("rb") as f:
            boot, entries = read_directory(f)
            exe = read_extent(f, *entries[boot])
            cls.resources = {k: read_extent(f, *entries[k]) for k in ("FF_SYS.LPK", "TEXT/MLIST.LPK", "NPK_WM.NPK")}
        base, cls.entry_point, cls.gp = header(exe)
        # Use the linked code and data, retaining the disc image for the remaining ranges.
        image = bytearray(exe[0x800:])
        for address, data in linked.items():
            offset = address - base
            image[offset:offset + len(data)] = data
        cls.images = {base: image}
        cls.display = {name for unit in DISPLAY_UNITS for name in object_code(ROOT / f"build/GUIDE/main/{unit}.o")[2]}

    def setUp(self):
        super().setUp()
        self.calls = []
        for name, addr in self.sym.items():
            # The display functions run only in the tests that call use_display.
            if name.startswith("Guide") and (name not in self.functions or name in self.display):
                self.services[addr] = lambda *args, n=name: self.calls.append((n, args)) or 0
        for name in ("SsSetMVol", "SsInit", "SsSetTableSize", "SsSetTickMode", "SsVabTransCompleted",
                     "EnterCriticalSection", "ExitCriticalSection", "ChangeClearPAD", "BiosInitPad",
                     "BiosPadInit", "BiosStartPad", "BiosStopPad", "SysEnqIntRP", "SysDeqIntRP",
                     "CdSearchFile", "ResetCallback", "printf", "SetGeomOffset", "SetGeomScreen",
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

    def stub_calls(self, *names):
        for name in names:
            self.services[self.sym[name]] = lambda *a, n=name: self.calls.append((n, a)) or 0

    def test_sequence_open_and_stop_order(self):
        s, m = self.sym, self.mem
        data = 0x80104000
        self.stub_calls("SsUtSetReverbDepth", "SsSetMVol", "SsSeqSetVol", "VSync", "SsSeqStop")
        m.write16(s["g_SequenceVolume"], 49)
        # Even a failed open is followed by both volume calls.
        for handle in (5, 0xFFFFFFFF):
            with self.subTest(handle=handle):
                self.calls.clear()
                self.services[s["SsSeqOpen"]] = lambda *a: self.calls.append(("open", a)) or handle
                self.assertEqual(self.call(s["GuideOpenSequence"], data, 7), handle)
                self.assertEqual([name for name, _ in self.calls],
                                 ["SsUtSetReverbDepth", "open", "SsSetMVol", "SsSeqSetVol"])
                self.assertEqual([a[:2] for _, a in self.calls[:3]], [(0, 0), (data, 7), (127, 127)])
                self.assertEqual(self.calls[3][1][:3], (handle, 49, 49))
        self.calls.clear()
        self.call(s["GuideStopSequence"], 5)
        self.assertEqual([name for name, _ in self.calls], ["SsSeqSetVol", "VSync", "SsSeqStop"])
        self.assertEqual(self.calls[0][1][:3], (5, 0, 0))
        self.assertEqual(self.calls[1][1][0], 0)
        self.assertEqual(self.calls[2][1][0], 5)

    def test_guide_glyph_tables_and_bitmap(self):
        s, m = self.sym, self.mem
        # The tables are sorted independently. Check both ends of each populated full-width table.
        for suffix, count in (("84BE", 231), ("875D", 2), ("9872", 1119), ("EAA4", 21)):
            codes, pixels = s[f"g_Font{suffix}Codes"], s[f"g_Font{suffix}Pixels"]
            self.assertEqual(m.read32(s[f"g_Font{suffix}Count"]), count)
            for i in (0, count // 2, count - 1):
                code = m.read16(codes + 2 * i)
                self.assertEqual(self.call(s["GuideFullGlyph"], code, 14), pixels + 28 * i)
        self.assertEqual(self.call(s["GuideFullGlyph"], 0xFFFF, 14), 0xFFFFFFFF)
        self.assertEqual(self.call(s["GuideHalfGlyph"], 0x20, 14), s["g_BlankGlyph"])
        # Shift-JIS zero maps to code 0x0F, the eighth entry in the packed table.
        self.assertEqual(m.read16(s["g_HalfCodes"] + 7 * 2), 0x0F)
        self.assertEqual(self.call(s["GuideHalfGlyph"], 0x824F, 14), s["g_HalfPixels"] + 7 * 16)
        # One byte becomes eight four-bit pixels, with the most significant bit drawn first.
        glyph, dst = s["g_Font84BEPixels"], 0x80104000
        m.write_bytes(glyph, b"\x80\x01")
        self.call(s["GuideExpandFullGlyph"], 0x8140, dst, 16, 7, 2, 1)
        self.assertEqual(struct.unpack("<4I", m.read_bytes(dst, 16)),
                         (0x22222227, 0x72222222, 0x22222222, 0x22222222))

    def setup_text_grid(self):
        s, m = self.sym, self.mem
        grid, ops = 0x80104000, 0x80075748

        def invoke(slot, name, *args):
            callback = m.read32(ops + slot)
            self.assertEqual(callback, s["Guide" + name])
            return self.call(callback, grid, *args)

        invoke(0x0C, "InitTextGrid", ops)
        invoke(0x18, "SetGridSize", 32, 24, 4, 3, 5)
        self.assertEqual(invoke(0x60, "GridColumnWidth"), 8)
        self.assertEqual(invoke(0x64, "GridRowHeight"), 14)
        return grid, invoke

    def test_text_grid_buffers_and_circular_scroll(self):
        s, m = self.sym, self.mem
        grid, invoke = self.setup_text_grid()
        cells, uploads = 0x80105000, []

        def capture(rect, arg, *_):
            uploads.append((struct.unpack("<4h", m.read_bytes(rect, 8)), arg))
            return 0

        self.services[s["LoadImage"]] = self.services[s["ClearImage"]] = capture
        invoke(0x1C, "SetGridBuffers", 0x34, cells)
        self.assertEqual(struct.unpack("<4I", m.read_bytes(grid + 56, 16)), (cells, 0, cells + 12, cells + 24))
        m.write_bytes(cells, bytes([0x55]) * 37)
        invoke(0x14, "SetGridTexture", 320, 80, 512, 16)
        self.assertEqual(uploads, [((512, 16, 16, 1), s["g_DefaultTextPalette"]), ((320, 80, 8, 42), 0)])
        self.assertEqual(m.read_bytes(cells, 37), bytes(36) + b"U")
        invoke(0x38, "MoveGridPen", 3, 2)
        for row in range(4):
            m.write_bytes(cells, bytes(range(36)))
            invoke(0x2C, "ScrollTextGrid")
            self.assertEqual(uploads[-1], ((320, 80 + row % 3 * 14, 8, 14), 0))
            expected = bytearray(range(36))
            for plane in range(3):
                start = plane * 12 + row % 3 * 4
                expected[start:start + 4] = bytes(4)
            self.assertEqual(m.read_bytes(cells, 36), bytes(expected))
            self.assertEqual(invoke(0x44, "GridFirstRow"), row + 1)
            self.assertEqual(invoke(0x40, "GridRow"), 2)
            self.assertEqual(invoke(0x3C, "GridColumn"), 0)
        invoke(0x28, "ClearTextGrid")
        self.assertEqual(m.read_bytes(grid + 28, 8), bytes(8))

    def test_text_grid_refresh_in_display_order(self):
        s, m = self.sym, self.mem
        grid, invoke = self.setup_text_grid()
        cells = 0x80105000
        invoke(0x1C, "SetGridBuffers", 0x1C, cells)
        # Row 1 is displayed first. The underscore and @ encodings consume two and three bytes.
        m.write_bytes(cells, bytes([65, 0, 0, 0, 0x81, 0x40, 95, 49, 64, 0x82, 0x4F, 66]))
        m.write_bytes(cells + 12, bytes(0x70 + i for i in range(12)))
        m.write_bytes(cells + 24, bytes(range(12)))
        position = struct.pack("<4h", 1, 5, 2, 1)
        m.write_bytes(grid + 28, position)
        calls = []

        def put(cursor, text, *_):
            self.assertEqual(cursor, grid)
            calls.append((text - cells, *struct.unpack("<4h", m.read_bytes(cursor + 32, 8)), m.read8(cursor + 44)))
            m.write16(cursor + 32, 99)
            return 0xFFFFFFFF

        self.services[s["GuidePutGridCharacter"]] = put
        invoke(0x78, "RefreshTextGrid")
        self.assertEqual(calls, [(4, 0, 0, 7, 4, 4), (6, 2, 0, 7, 6, 6), (8, 0, 1, 7, 8, 8),
                                 (11, 3, 1, 7, 11, 11), (0, 0, 2, 7, 0, 0)])
        self.assertEqual(m.read_bytes(grid + 28, 8), position)

    def test_text_grid_scroll_timing_and_colors(self):
        grid, invoke = self.setup_text_grid()
        m = self.mem
        invoke(0x48, "SetGridColors", 7, 3)
        invoke(0x58, "SaveGridColors")
        invoke(0x48, "SetGridColors", 0xFFFFFFFF, 2)
        self.assertEqual(m.read_bytes(grid + 36, 4), struct.pack("<hh", 7, 2))
        invoke(0x5C, "RestoreGridColors")
        self.assertEqual(m.read_bytes(grid + 36, 4), struct.pack("<hh", 7, 3))
        invoke(0x4C, "SetGridStyle", 0x91)
        self.assertEqual(invoke(0x50, "GridStyle"), 0x91)
        self.assertEqual(invoke(0x80, "UpdateGridScroll"), 0)
        invoke(0x84, "SetGridScroll", 7, 1, 1)
        # Reaching the cell height does not finish a scroll. It must exceed it.
        for active, y in ((1, 0), (1, 7), (1, 7), (1, 14), (1, 14), (0, 0)):
            self.assertEqual(invoke(0x80, "UpdateGridScroll"), active)
            self.assertEqual(m.read16(grid + 74), y)
        invoke(0x84, "SetGridScroll", 0, 0, 1)
        self.assertEqual(invoke(0x80, "UpdateGridScroll"), 1)
        self.assertEqual(m.read16(grid + 74), 14)
        self.assertEqual(invoke(0x80, "UpdateGridScroll"), 0)

    def test_glyph_line_word_boundaries(self):
        s, m = self.sym, self.mem
        line = s["g_LinePixels"]
        for width, code, pattern in (("Half", 0x824F, bytes([0x81, 0x3C])),
                                     ("Full", 0x8140, bytes([0x81, 0x18, 0x3C, 0xC3]))):
            bitmap = self.call(s[f"Guide{width}Glyph"], code, 2)
            m.write_bytes(bitmap, pattern)
            for x in (8, 11, 15):
                with self.subTest(width=width, x=x):
                    m.write32(s["g_LinePixelX"], x)
                    m.write_bytes(line, bytes(640))
                    self.call(s[f"GuideBlit{width}Glyph"], code, 7, 2, 2)
                    expected = bytearray(640)
                    for row in range(2):
                        size = len(pattern) // 2
                        for i, byte in enumerate(pattern[row * size:(row + 1) * size]):
                            for bit in range(8):
                                pixel = x + i * 8 + bit
                                color = 7 if byte & (0x80 >> bit) else 2
                                expected[row * 320 + pixel // 2] |= color << (4 * (pixel % 2))
                    self.assertEqual(m.read_bytes(line, 640), bytes(expected))

    def test_sequence_tick_guard_and_open_tracks(self):
        s, m = self.sym, self.mem
        table = 0x80104000
        del self.services[s["SsSetTableSize"]]
        self.call(s["SsSetTableSize"], table, 2, 1)
        self.stub_calls("_SsVmFlush", "_SsSndPlay", "_SsSndCrescendo", "_SsSndTempo", "_SsSndStop")
        m.write32(s["_snd_openflag"], 2)
        m.write32(table + 0x90, 1)
        m.write32(table + 172 + 0x90, 0xD5)
        m.write32(s["_snd_ev_flag"], 1)
        self.call(s["SsSeqCalledTbyT"])
        self.assertEqual(self.calls, [])
        m.write32(s["_snd_ev_flag"], 0)
        self.call(s["SsSeqCalledTbyT"])
        # Both tempo bits call the same routine before the stop flag clears the track.
        self.assertEqual([n for n, _ in self.calls], ["_SsVmFlush", "_SsSndPlay", "_SsSndCrescendo",
                                                     "_SsSndTempo", "_SsSndTempo", "_SsSndStop"])
        self.assertTrue(all(a[:2] == (1, 0) for _, a in self.calls[1:]))
        self.assertEqual(m.read32(table + 0x90), 1)
        self.assertEqual(m.read32(table + 172 + 0x90), 0)
        self.assertEqual(m.read32(s["_snd_ev_flag"]), 0)

    def setup_sound_program(self):
        s, m = self.sym, self.mem
        score, header, programs, tones = 0x80104000, 0x80105000, 0x80106000, 0x80107000
        m.write32(s["_ss_score"] + 4, score)
        m.write16(s["kMaxPrograms"], 128)
        m.write8(s["_svm_vab_used"] + 2, 1)
        for key, addr in (("vh", header), ("pg", programs), ("tn", tones)):
            m.write32(s["_svm_vab_" + key] + 8, addr)
        m.write8(header + 24, 127)
        program = programs + 3 * 16
        m.write8(program + 1, 127)
        m.write8(program + 4, 64)
        m.write32(program + 8, 1)  # Program 3 uses the second group of 16 tones.
        return score, program, tones + 16 * 32

    def setup_program_voices(self):
        # Same sequence and program, different banks. Only voice 1 belongs to bank 2.
        s, m = self.sym, self.mem
        score, _, tones = self.setup_sound_program()
        tone = tones + 2 * 32
        m.write_bytes(tone + 2, bytes([127, 64, 60, 0]))  # Volume, pan, center note, shift.
        m.write_bytes(tone + 12, bytes([2, 2]))  # Bend range in semitones.
        m.write16(score + 0x74, 127)
        m.write16(score + 0x76, 127)
        m.write8(s["_SsVmMaxVoice"], 2)
        for i in range(2):
            voice = s["_svm_voice"] + 52 * i
            m.write16(voice + 8, 127)
            m.write_bytes(voice + 12, struct.pack("<6h", 60, 1, 1, 3, 2, i + 1))
        m.write16(s["_svm_sreg_dirty"], 0)
        return s["_svm_sreg_buf"] + 16

    def setup_data_entry(self):
        s, m = self.sym, self.mem
        score, program, tones = self.setup_sound_program()
        m.write8(program, 2)
        m.write8(score + 0x12, 5)  # Channel 5 selects program 3 in bank 2.
        m.write8(score + 0x2C + 5, 3)
        m.write16(score + 0x4C, 2)
        m.write_bytes(tones, bytes(range(64)))
        stream = 0x80108000
        m.write32(score + 4, stream)
        m.write_bytes(stream, bytes([0x81, 1, 3, 0, 7]))
        return score, tones, stream

    def test_data_entry_rpn(self):
        s, m = self.sym, self.mem
        score, tones, stream = self.setup_data_entry()
        # Tuning reads and writes both tones but leaves center and shift unchanged.
        for parameter in (1, 2, 0):
            for value in (0, 64, 65, 81, 82, 127, 128, 255):
                with self.subTest(parameter=parameter, value=value):
                    m.write32(score + 4, stream)
                    m.write8(score + 0x13, parameter)
                    m.write8(score + 0x29, 2)
                    self.call(s["_SsContDataEntry"], 1, 0, value)
                    expected = bytearray(range(64))
                    if parameter == 0:
                        for offset in (12, 13, 44, 45):
                            expected[offset] = value & 0x7F
                    self.assertEqual(m.read_bytes(tones, 64), bytes(expected))
                    self.assertEqual(m.read8(score + 0x29), 0)
                    self.assertEqual(m.read32(score + 4), stream + 2)
                    self.assertEqual(m.read32(score + 0x88), 1290)

    def test_data_entry_loop_and_nrpn_priority(self):
        s, m = self.sym, self.mem
        score, tones, stream = self.setup_data_entry()
        # The pending loop consumes the first value, then RPN takes precedence over NRPN.
        m.write8(score + 0x27, 1)
        m.write_bytes(score + 0x29, bytes([2, 2]))
        m.write8(score + 0x14, 1)  # Unsupported RPN bank, still consumes one delta.
        m.write8(score + 0x16, 1)
        m.write32(s["SsFCALL"] + 17 * 4, s["_SsSetNrpnVabAttr0"])
        self.call(s["_SsContDataEntry"], 1, 0, 5)
        self.assertEqual(m.read8(score + 0x10), 1)
        self.assertEqual(m.read_bytes(score + 0x27, 4), bytes([0, 5, 2, 2]))
        self.call(s["_SsContDataEntry"], 1, 0, 7)
        self.assertEqual(m.read_bytes(score + 0x29, 2), bytes([0, 2]))
        self.assertEqual(m.read_bytes(tones, 64), bytes(range(64)))
        # NRPN 0 sets priority. Tone 16 selects every tone in this program.
        self.call(s["_SsContDataEntry"], 1, 0, 97)
        self.assertEqual((m.read8(tones), m.read8(tones + 32)), (0, 97))
        self.assertEqual(m.read8(score + 0x2A), 0)
        m.write8(score + 0x2A, 2)
        m.write8(score + 0x16, 16)
        self.call(s["_SsContDataEntry"], 1, 0, 112)
        self.assertEqual((m.read8(tones), m.read8(tones + 32)), (112, 112))
        self.assertEqual(m.read32(score + 4), stream + 5)
        self.assertEqual(m.read32(score + 0x80), 1290 + 30 + 70)

    def test_program_volume_and_pan(self):
        s, m = self.sym, self.mem
        reg = self.setup_program_voices()
        # The disc clamps zero pan to one, leaving a small signal on the right.
        for volume, pan, mono, left, right in (
            (127, 0, 0, 16383, 4), (127, 32, 0, 16383, 4226), (127, 64, 0, 16383, 16383),
            (127, 96, 0, 3966, 16383), (127, 127, 0, 0, 16383), (127, 0x140, 0, 16383, 16383),
            (0, 64, 0, 1, 1), (64, 64, 0, 4160, 4160), (127, 127, 1, 16383, 16383),
        ):
            with self.subTest(volume=volume, pan=pan, mono=mono):
                m.write16(s["_svm_stereo_mono"], mono)
                m.write8(s["_svm_sreg_dirty"] + 1, 4)
                self.assertEqual(self.call(s["_SsVmSetVol"], 1, 2, 3, volume, pan), 1)
                self.assertEqual((m.read16(reg), m.read16(reg + 2)), (left, right))
                self.assertEqual(m.read_bytes(s["_svm_sreg_dirty"], 2), bytes([0, 7]))

    def test_program_pitch_bend(self):
        s, m = self.sym, self.mem
        reg = self.setup_program_voices()
        # The two sides of the wheel use different divisors. A step above center still rounds to unity.
        for bend, pitch in ((0, 0xE33), (32, 0xF0C), (63, 0xFF1), (64, 0x1000),
                            (65, 0x1000), (96, 0x10F3), (127, 0x11F5)):
            with self.subTest(bend=bend):
                m.write8(s["_svm_sreg_dirty"] + 1, 3)
                self.assertEqual(self.call(s["_SsVmPitchBend"], 1, 2, 3, bend), 1)
                self.assertEqual(m.read16(reg + 4), pitch)
                self.assertEqual(m.read_bytes(s["_svm_sreg_dirty"], 2), bytes([0, 7]))

    def test_sound_pause_and_replay_flags(self):
        s, m = self.sym, self.mem
        table = 0x80104000
        del self.services[s["SsSetTableSize"]]
        self.call(s["SsSetTableSize"], table, 2, 3)
        track = table + 5 * 172
        m.write_bytes(track + 0x74, struct.pack("<HH", 51, 117))
        m.write32(track + 0x90, 0x49)
        self.call(s["SsSepPause"], 1, 2)
        self.assertEqual(m.read_bytes(track + 0x78, 4), struct.pack("<HH", 51, 117))
        self.assertEqual(m.read32(track + 0x90), 0x42)
        self.call(s["SsSepReplay"], 1, 2)
        self.assertEqual(m.read32(track + 0x90), 0x49)
        for flag in (4, 0x100, 0x200):
            m.write32(track + 0x90, flag | 2)
            self.call(s["SsSepReplay"], 1, 2)
            self.assertEqual(m.read32(track + 0x90), flag | 2)

    def test_spu_transfer_address(self):
        s, m = self.sym, self.mem
        for address, result in ((0x1010, 0x1010), (0x1011, 0x1018), (0x7FFF8, 0x7FFF8),
                                (0x100F, 0), (0x7FFF9, 0)):
            with self.subTest(address=address):
                m.write16(s["_spu_tsa"], 0x1234)
                self.assertEqual(self.call(s["SpuSetTransferStartAddr"], address), result)
                self.assertEqual(m.read16(s["_spu_tsa"]), result >> 3 if result else 0x1234)

    def test_sound_track_table_and_replay(self):
        s, m = self.sym, self.mem
        table, stride = 0x80104000, 172
        del self.services[s["SsSetTableSize"]]
        m.write_bytes(table, b"\x55" * (6 * stride + 4))
        self.call(s["SsSetTableSize"], table, 2, 3)
        self.assertEqual(m.read32(s["_ss_score"]), table)
        self.assertEqual(m.read32(s["_ss_score"] + 4), table + 3 * stride)
        for i in range(6):
            track = table + i * stride
            self.assertEqual(m.read8(track + 0x3C), 0xFF)
            self.assertEqual(m.read_bytes(track + 0x74, 8), struct.pack("<4H", 127, 127, 127, 127))
            self.assertEqual(m.read32(track + 0x90), 0)
        self.assertEqual(m.read32(table + 6 * stride), 0x55555555)

        # The second track of the second sequence must not alias the first.
        track = table + 4 * stride
        m.write32(track + 0x90, 0x10A)
        self.call(s["_SsSndReplay"], 1, 1)
        self.assertEqual(m.read8(track + 0x2B), 1)
        self.assertEqual(m.read32(track + 0x90), 0x102)
        self.assertEqual(m.read8(track - stride + 0x2B), 0x55)

    def test_stream_ring_free_preserves_header_type(self):
        s, m = self.sym, self.mem
        ring, count = 0x80104000, 5
        m.write32(s["StRingAddr"], ring)
        m.write32(s["StRingSize"], count)
        m.write32(s["StRingIdx3"], 1)
        for i in range(count):
            m.write_bytes(ring + i * 32, struct.pack("<4H", 4, 0x8001, i, 2))
        # Frame data starts after all headers. Each sector contributes 504 words.
        base = ring + count * 32 + 2 * 504 * 4
        headers = lambda: [m.read32(ring + 32 * i) for i in range(count)]
        self.assertEqual(self.call(s["StFreeRing"], base), 0)
        self.assertEqual(headers(), [0x80010004, 0x80010004, 0x80010000, 0x80010000, 0x80010004])
        self.assertEqual(m.read32(s["StRingIdx3"]), 4)
        # Releasing an unlocked frame fails. Initialization clears the type as well as the id.
        m.write32(s["StRingIdx3"], 0)
        self.assertEqual(self.call(s["StFreeRing"], base), 1)
        self.assertEqual(m.read32(s["StRingIdx3"]), 0)
        self.call(s["init_ring_status"], 1, 3)
        self.assertEqual(headers(), [0x80010004, 0, 0, 0, 0x80010004])
        self.assertEqual(m.read32(ring + 2 * 32 + 4), 0x00020002)

    def test_cd_position_carries(self):
        s, m = self.sym, self.mem
        pos = s["g_FilePosition"]
        for sectors, expected in ((0, "095973"), (1, "095974"), (2, "100000"),
                                  (77, "100100"), (4502, "110000")):
            with self.subTest(sectors=sectors):
                m.write_bytes(pos, bytes.fromhex("09597342"))
                self.call(s["GuideAdvancePosition"], pos, sectors)
                self.assertEqual(m.read_bytes(pos, 4), bytes.fromhex(expected + "42"))

    def test_cd_seek_rounds_up(self):
        s, m = self.sym, self.mem
        m.write16(s["g_FileSource"], 1)
        m.write_bytes(s["g_OpenFile"], bytes.fromhex("00597403"))
        self.stub_calls("CdSync", "CdControl")
        self.call(s["GuideSeekFile"], 2049)
        self.assertEqual(m.read_bytes(s["g_FilePosition"], 4), bytes.fromhex("01000103"))
        self.assertEqual(m.read32(s["g_SeekPosition"]), 2049)
        self.assertEqual([name for name, args in self.calls], ["CdSync", "CdControl"])
        self.assertEqual(self.calls[-1][1][:3], (2, s["g_FilePosition"], 0))

    def test_host_block_reads(self):
        dst = 0x80108000
        for last, result in ((17, 32785), (0, 32768), (9, 32777), (-1, 0xFFFFFFFF)):
            with self.subTest(last=last):
                requests = []
                replies = iter((32768, last))

                def read(*args):
                    requests.append(args[:4])
                    return next(replies)

                self.services[self.sym["GuideHostRead"]] = read
                block = self.sym["GuideReadBlock"]
                self.assertEqual(self.call(block, 7, dst, 0), 0)
                self.assertEqual(requests, [])
                self.assertEqual(self.call(block, 7, dst, 32785), result)
                self.assertEqual(requests, [(0, 7, 32768, dst), (0, 7, 17, dst + 32768)])

    def test_host_reopen(self):
        s, m = self.sym, self.mem
        root, name, dst = 0x80104000, 0x80104200, 0x80108000
        m.write_bytes(root, b"dev/\0")
        m.write_bytes(name, b"test.lpk\0")
        m.write32(s["g_PadSignature"], 0x6227)
        self.call(s["GuideSetSource"], 3, root)
        self.assertEqual(m.read32(s["g_StreamBlocks"]), s["GuideReadBlock"])
        self.assertEqual(m.read32(s["g_ReceiveBlocks"]), 0)

        def copy(dst, src, *_):
            data = m.read_bytes(src, 32).split(b"\0")[0]
            m.write_bytes(dst, data + b"\0")
            return dst

        self.services[s["strcpy"]] = copy
        self.services[s["strcat"]] = lambda d, p, *_: copy(d + len(m.read_bytes(d, 64).split(b"\0")[0]), p)
        self.services[s["GuideHostOpen"]] = lambda *_: 7
        self.stub_calls("GuideHostSeek", "GuideHostClose")
        self.call(s["GuideOpenArchive"], name)
        self.assertEqual(m.read_bytes(s["g_HostPath"], 13), b"dev/test.lpk\0")
        self.assertEqual(self.calls[-1][0], "GuideHostClose")
        self.call(s["GuideSeekFile"], 2049)
        self.assertEqual(m.read32(s["g_HostOffset"]), 4096)
        self.assertEqual(m.read32(s["g_SeekPosition"]), 2049)
        reads = []
        self.services[s["GuideHostRead"]] = lambda *a: reads.append(a[:4]) or 53
        self.call(s["GuideReadFile"], 3000, dst)
        self.assertEqual(reads, [])
        self.assertEqual(self.call(s["GuideWaitRead"], 0), 0)
        self.assertEqual(reads, [(0, 7, 4096, dst)])
        self.assertEqual([a[:3] for n, a in self.calls if n == "GuideHostSeek"], [(7, 4096, 0)])
        self.assertEqual(m.read32(s["g_HostOffset"]), 4149)
        self.assertEqual(m.read32(s["g_FileReading"]), 0)
        self.call(s["GuideWaitRead"], 0)
        self.assertEqual(len(reads), 1)

    def test_file_index_prefix_and_fallback(self):
        s, m = self.sym, self.mem
        names, records, name, out = 0x80104000, 0x80105000, 0x80106000, 0x80107000
        m.write_bytes(name, b"FILE;1\0")
        m.write32(names, name + 1)
        m.write32(names + 4, name)
        self.call(s["GuideIndexFiles"], names, records, 2)
        m.write_bytes(records, bytes(range(48)))
        self.services[s["strstr"]] = lambda text, pattern, *_: pattern
        self.calls.clear()
        self.assertEqual(self.call(s["GuideFindIndexedFile"], out, name), 1)
        self.assertEqual(m.read_bytes(out, 24), bytes(range(24, 48)))
        self.assertEqual(self.calls, [])
        m.write32(s["g_FileCount"], 1)
        self.assertEqual(self.call(s["GuideFindIndexedFile"], out, name), 1)
        self.assertEqual(self.calls[0][0], "CdSearchFile")
        self.assertEqual(self.calls[0][1][:2], (out, name))

    def test_disc_read_retry(self):
        s, m = self.sym, self.mem
        m.write16(s["g_FileSource"], 1)
        m.write32(s["g_ReadSectors"], 3)
        m.write32(s["g_ReadDestination"], 0x80104000)
        results = iter((-1, 0, 0))
        self.services[s["CdReadSync"]] = lambda *_: next(results)
        self.stub_calls("CdSync", "CdControl", "CdRead")
        self.assertEqual(self.call(s["GuideWaitRead"], 0), 0)
        self.assertEqual([n for n, _ in self.calls], ["printf", "CdSync", "CdControl", "CdRead", "VSync"])
        self.assertEqual(self.calls[2][1][:3], (2, s["g_FilePosition"], 0))
        self.assertEqual(self.calls[3][1][:3], (3, 0x80104000, 128))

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

    def test_disc_callbacks(self):
        s, m = self.sym, self.mem
        installed = {"Ready": 0x80100100, "Sync": 0x80100200}
        original = installed.copy()

        def swap(kind, cb):
            old = installed[kind]
            installed[kind] = cb
            return old

        for kind in installed:
            self.services[s[f"Cd{kind}Callback"]] = lambda cb, *_, k=kind: swap(k, cb)
        self.call(s["GuideBeginDisc"])
        self.call(s["GuideBeginDisc"])
        for kind in installed:
            self.assertEqual(installed[kind], s[f"GuideDisc{kind}"])
            self.assertEqual(m.read32(s[f"g_Prev{kind}"]), original[kind])
        self.call(s["GuideEndDisc"])
        self.assertEqual(installed, original)
        self.assertEqual([n for n, _ in self.calls], ["EnterCriticalSection", "ExitCriticalSection"] * 3)

    def test_disc_command_sequence(self):
        s, m = self.sym, self.mem
        result, dst = 0x80104000, 0x80108000
        commands, sectors = [], []
        self.services[s["CdControlF"]] = lambda cmd, *_: commands.append(cmd) or 1
        self.services[s["CdGetSector"]] = lambda ptr, n, *_: sectors.append((ptr, n)) or 1
        for name in ("puts", "CdReadyCallback", "CdSyncCallback"):
            self.services[s[name]] = lambda *_: 0

        m.write8(result, 0)
        m.write32(s["g_ReceiveBlocks"], 0)
        self.call(s["GuideReadSectors"], 2, dst)
        for state in (2, 3):
            self.call(s["GuideDiscSync"], 2, result)
            self.assertEqual(m.read32(s["g_DiscState"]), state)
        for left in (1, 0):
            self.call(s["GuideDiscReady"], 1, result)
            self.assertEqual(m.read32(s["g_DiscRemaining"]), left)
        self.assertEqual(sectors, [(dst, 512), (dst + 2048, 512)])
        self.assertEqual(commands, [14, 21, 6, 9])
        self.assertEqual(m.read32(s["g_DiscState"]), 4)
        self.call(s["GuideDiscSync"], 2, result)
        self.assertEqual(m.read32(s["g_DiscState"]), 0xFFFFFFFF)

        # The seek error path falls through to the read retry, issuing both commands.
        commands.clear()
        m.write32(s["g_DiscState"], 2)
        m.write8(result, 1)
        self.call(s["GuideDiscSync"], 2, result)
        self.assertEqual(commands, [21, 6])
        self.assertEqual(m.read32(s["g_CommandRetries"]), 2)

    def test_disc_read_timeout(self):
        s, m = self.sym, self.mem
        m.write16(s["g_FileSource"], 2)
        for name in ("CdFlush", "CdReadyCallback", "CdSyncCallback", "puts", "CdControlF"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        self.call(s["GuideReadSectors"], 3, 0x80100000)
        self.assertEqual(self.call(s["GuidePollDisc"], 1), 3)
        frames = []

        def tick(*_):
            frames.append(m.read32(s["g_DiscRemaining"]))
            if len(frames) == 60:
                m.write32(s["g_DiscRemaining"], 2)
            if len(frames) == 122:
                m.write32(s["g_DiscRemaining"], 0)
            return 0

        self.services[s["VSync"]] = tick
        self.assertEqual(self.call(s["GuidePollDisc"], 0), 0)
        self.assertEqual(frames, [3] * 60 + [2] * 61 + [3])
        self.assertEqual([n for n, _ in self.calls].count("CdFlush"), 1)
        self.assertEqual([a[0] for n, a in self.calls if n == "CdControlF"], [14, 14])
        self.assertEqual(m.read32(s["g_DiscCursor"]), 0x80100000)

    def test_file_read_dispatch(self):
        s, m = self.sym, self.mem
        dst = 0x80100000
        self.services[s["GuideReadSectors"]] = lambda *a: self.calls.append(("GuideReadSectors", a)) or 0
        self.services[s["CdRead"]] = lambda *args: self.calls.append(("CdRead", args)) or 1
        for source, size, sectors in ((0, 0, 0), (1, 2048, 1), (2, 2049, 2)):
            m.write16(s["g_FileSource"], source)
            self.calls.clear()
            self.call(s["GuideStartRead"], size, dst)
            self.assertEqual(m.read32(s["g_ReadDestination"]), dst)
            self.assertEqual(m.read32(s["g_ReadSectors"]), sectors)
            self.assertEqual(m.read32(s["g_FileReading"]), 1)
            if source == 0:
                self.assertEqual(self.calls, [])
            elif source == 1:
                self.assertEqual(self.calls[0][0], "CdRead")
                self.assertEqual(self.calls[0][1][:3], (1, dst, 0x80))
            else:
                self.assertEqual(self.calls[0][0], "GuideReadSectors")
                self.assertEqual(self.calls[0][1][:2], (2, dst))

    def test_archive_sector_countdown(self):
        s, m = self.sym, self.mem
        data = self.resources["TEXT/MLIST.LPK"]
        expected, _ = chunks(data)
        self.call(s["GuideSetBlockBuffer"], 0x80104000)
        self.call(s["GuideReadArchive"], s["g_BankBody"], 0xA716)
        self.assertEqual(m.read32(s["g_SectorsLeft"]), 21)
        receive = m.read32(s["g_ReceiveBlocks"])
        self.assertEqual(receive, s["GuideReceiveArchive"])

        def sector(dst, words, *_):
            self.assertEqual(words, 512)
            m.write_bytes(dst, data[offset:offset + 2048])
            return 1

        self.services[s["CdGetSector"]] = sector
        offset = 2048
        self.assertEqual(self.call(receive) & 0xFFFFFFFF, 0xFFFFFFFF)
        self.assertEqual(m.read32(s["g_SectorsLeft"]), 21)
        self.assertEqual(self.call(s["GuideStreamSize"]), 0)
        offset = 0
        self.assertEqual(self.call(receive), 40)
        size = self.call(s["GuideStreamSize"])
        self.assertGreater(size, 0)
        self.assertEqual(m.read_bytes(s["g_BankBody"], size), expected[:size])
        self.assertEqual(m.read32(s["g_SectorsLeft"]), 20)

    def test_packed_chunk_spacing(self):
        s, m = self.sym, self.mem
        dst = 0x80100000
        self.call(s["GuideSetBlockBuffer"], 0x80104000)
        self.call(s["GuideBeginPackedRead"], dst)
        reads = []

        def chunk(ptr, words, *_):
            reads.append((ptr, words))
            left = 4 - len(reads)
            m.write_bytes(ptr, struct.pack("<IhhBB", left, 10, 1025 if left > 1 else 1, 1, 68 - left))
            return 1

        self.services[s["CdGetSector"]] = chunk
        receive = m.read32(s["g_ReceiveBlocks"])
        self.assertEqual(receive, s["GuideReceivePacked"])
        self.assertEqual(self.call(receive), 1)
        self.assertEqual(self.call(receive), 0)
        self.assertEqual(reads, [(dst, 256), (dst + 1028, 256), (dst + 2056, 256)])
        self.assertEqual(m.read32(s["g_NextBlock"]), dst + 3080)
        self.call(s["GuideEndPackedRead"], dst)
        self.assertEqual(m.read_bytes(dst, 3), b"ABC")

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

    def test_deferred_bank_read(self):
        s, m = self.sym, self.mem
        for name in ("GuideReadFile", "GuideStartRead", "GuideSeekFile", "GuideWaitRead"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        files = 0x80100000
        m.write_bytes(files, struct.pack("<9I", 0, 100, 2048, 1024, 1000, 4096, 512, 460, 6144))
        m.write8(s["g_DeferBodyRead"], 1)
        self.services[s["SsVabOpenHead"]] = lambda *_: 3
        self.call(s["GuideSetBlockBuffer"], 0x80104000)
        m.write_bytes(s["g_BankHeader"], struct.pack("<Ihh", 1, 8, 0))
        self.call(s["GuideReadBank"], files)
        self.assertEqual(m.read32(s["g_PendingBank"]), files)
        self.assertEqual(m.read16(s["g_GuideVab"]), 3)
        self.assertNotIn("GuideReadFile", [name for name, _ in self.calls])
        self.call(s["GuideReadPendingBank"])
        self.assertEqual(self.calls[-1][0], "GuideReadFile")
        self.assertEqual(self.calls[-1][1][:2], (1024, s["g_BankBody"]))
        transfers = []

        def transfer(buffer, size, bank, *_):
            transfers.append((buffer, size, bank))
            return -2 if len(transfers) == 1 else bank

        self.services[s["SsVabTransBodyPartly"]] = transfer
        self.calls.clear()
        self.call(s["GuideTransferBank"], files)
        self.assertEqual(transfers, [(s["g_BankBody"], 1000, 3), (s["g_BankBody"], 460, 3)])
        self.assertEqual(m.read32(s["g_PendingBank"]), 0)
        self.assertEqual([a[0] for n, a in self.calls if n == "GuideSeekFile"], [4096, 6144])
        self.assertEqual([a[0] for n, a in self.calls if n == "GuideReadFile"], [512])
        self.assertEqual(self.calls[-1][1][:2], (2048, s["g_SequenceData"]))

    def test_guide_tmd_packet_clears_unused_fields(self):
        s, m = self.sym, self.mem
        packet, out = 0x80104000, 0x80104100
        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val]) * size) or dst
        # A translucent flat triangle uses one normal and has no UVs or fourth vertex.
        m.write_bytes(packet, struct.pack("<I4B4H", 0x22000304, 5, 6, 7, 0, 9, 10, 11, 12))
        m.write_bytes(out, bytes([0xA5]) * 124)
        self.assertEqual(self.call(s["unpack_packet"], packet, out), 16)
        expected = bytearray(120)
        struct.pack_into("<I", expected, 0, 0x22000304)
        expected[4:16] = bytes([5, 6, 7, 0]) * 3
        struct.pack_into("<8H", expected, 104, 10, 11, 12, 0, 9, 9, 9, 0)
        self.assertEqual(m.read_bytes(out, 120), bytes(expected))
        self.assertEqual(m.read32(out + 120), 0xA5A5A5A5)

    def test_tim_placement(self):
        s, m = self.sym, self.mem
        data = 0x80104000
        clut, pixels = data + 12, data + 56
        m.write_bytes(data, struct.pack("<III4h", 0x10, 8, 44, 64, 10, 16, 1))
        m.write_bytes(pixels - 4, struct.pack("<I4h", 12 + 32 * 32 * 2, 128, 40, 32, 32))
        uploads = []
        self.services[s["LoadImage"]] = lambda rect, data, *_: uploads.append(
            (struct.unpack("<4h", m.read_bytes(rect, 8)), data)) or 0
        self.call(s["GuideLoadTim"], data, 88, 12, -1, 0)
        self.call(s["GuideLoadTim"], data, -1, 0, 32, 16)
        self.assertEqual(self.calls, [])
        self.assertEqual(uploads, [((64, 10, 16, 1), clut + 8), ((88, 12, 32, 32), pixels + 8),
                                   ((32, 16, 16, 1), clut + 8), ((128, 40, 32, 32), pixels + 8)])

        # The synchronous version used on detail pages waits once after both transfers.
        uploads.clear()
        self.services[s["DrawSync"]] = lambda mode, *_: uploads.append(("sync", mode)) or 0
        self.call(s["GuideLoadTimSync"], data, 512, 0, 0, 480)
        self.assertEqual(uploads, [((0, 480, 16, 1), clut + 8), ((512, 0, 32, 32), pixels + 8), ("sync", 0)])
        uploads.clear()
        self.call(s["GuideLoadTimSync"], data, 0xFFFFFFFF, 0, 0xFFFFFFFF, 0)
        self.assertEqual(uploads, [((64, 10, 16, 1), clut + 8), ((128, 40, 32, 32), pixels + 8), ("sync", 0)])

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
        interrupt = s["s_NextInterrupt"]
        self.assertEqual(s["s_PadHandlers"], interrupt + 4)
        m.write_bytes(interrupt, bytes([0xA5]) * 16)
        self.call(s["GuideInitPad"])
        self.assertEqual(self.call(s["GuideWaitForPadInit"]), 0)
        self.assertEqual(self.call(s["GuideGetPadActive"]), 1)
        self.assertEqual([name for name, _ in self.calls], [
            "printf", "EnterCriticalSection", "GuidePatchPadDriver", "ExitCriticalSection",
            "ChangeClearPAD", "EnterCriticalSection", "SysDeqIntRP", "SysEnqIntRP", "ExitCriticalSection",
            "BiosInitPad", "BiosStartPad", "ChangeClearPAD", "GuideEnablePadIrq"])
        packets = s["g_PadPackets"]
        self.assertEqual(self.calls[9][1], (packets, 32, packets + 32, 32))
        self.assertEqual([args[:2] for _, args in self.calls[6:8]], [(1, interrupt)] * 2)
        self.assertEqual([m.read32(interrupt + i) for i in (0, 4, 8, 12)], [0, s["ResetPadPort"], s["IsVBlank"], 0])
        self.call(s["GuideStopPads"])
        self.assertEqual([name for name, _ in self.calls[-5:]],
                         ["GuideDisablePadIrq", "BiosStopPad", "EnterCriticalSection", "SysDeqIntRP",
                          "ExitCriticalSection"])
        self.assertEqual(self.calls[-2][1][:2], (1, interrupt))
        # The stop routine does not clear the flag.
        self.assertEqual(m.read32(s["g_PadActive"]), 1)
        self.call(s["GuideSetPadActive"], 0)
        self.assertEqual(self.call(s["GuideGetPadActive"]), 0)

    def test_pad_patch_jump_targets(self):
        s, m = self.sym, self.mem
        # B0:57 returns a table of BIOS entry points. Give its pad routine two distinct targets.
        table, driver = 0x80100000, 0x80101000
        m.write32(table + 0x16C, driver)
        self.services[0xB0] = lambda *_: table
        self.services[0x8004DA00] = lambda *_: 0  # FlushCache
        self.services[driver + 0x884] = lambda *_: 1
        self.services[driver + 0x894] = lambda *_: 2
        for name in ("GuideEnablePadIrq", "GuideDisablePadIrq", "GuidePatchPadDriver"):
            self.services.pop(s[name], None)
        self.call(s["GuidePatchPadDriver"])
        self.assertEqual(self.call(s["GuideEnablePadIrq"]), 1)
        self.assertEqual(self.call(s["GuideDisablePadIrq"]), 2)

    def test_pad_patch_requires_both_stores(self):
        entries = json.loads((ROOT / "configs/GUIDE/main.json").read_text())["hasm"]
        sizes = {name: entry["size"] for name, entry in entries.items()}
        base, image = next(iter(self.images.items()))
        patch = self.sym["GuidePatchPadDriver"]
        first = self.sym["GuideEnablePadIrq"]
        words = words_at(image, base, first, first + 20)
        self.assertEqual(signs(words, first), {"pad_slot": "0x800bba28"})
        words[3] = 0x03E00008  # jr ra instead of the indirect jump
        self.assertNotIn("pad_slot", signs(words, first))
        for offset in (0x28, 0x38):
            changed = bytearray(image)
            changed[patch - base + offset] ^= 4
            with self.assertRaisesRegex(ValueError, "different slot"):
                check_pad_patch(entries, sizes, changed, base)
        del sizes["GuidePatchPadDriver"]
        with self.assertRaisesRegex(ValueError, "all three"):
            check_pad_patch(entries, sizes, image, base)

    def test_pad_vblank_and_port_reset(self):
        s, m = self.sym, self.mem
        # The emulator uses backing memory for these registers. Check both the mask and pending bit.
        for mask, status, active in ((0, 1, 0), (1, 0, 0), (2, 2, 0), (3, 5, 1)):
            m.write32(0x1F801074, mask)
            m.write32(0x1F801070, status)
            self.assertEqual(self.call(s["IsVBlank"]), active)
        m.write_bytes(0x1F801048, bytes([0xA5]) * 8)
        self.assertEqual(self.call(s["ResetPadPort"]), 0)
        self.assertEqual(struct.unpack("<4H", m.read_bytes(0x1F801048, 8)), (0xA5A5, 0, 0xA5A5, 0xA5A5))

    def test_disc_vlc_size_and_limit_word(self):
        # Run the disc routine. The limit word is data, immediately before the 48-byte setter.
        m = self.mem
        setter = self.sym["DecDCTvlc"] - 48
        limit = setter - 4
        previous = 0xFFFFFF
        self.assertEqual(m.read32(limit), previous)
        for size, expected in ((2, 4), (19, 38), (1, 0xFFFFFF), (7, 14), (0, 0xFFFFFF)):
            self.assertEqual(self.call(setter, size), previous)
            self.assertEqual(m.read32(limit), expected)
            previous = expected

    def test_movie_skip_mask_and_mouse(self):
        s, m = self.sym, self.mem
        self.stub_calls("DecDCTin", "DecDCTout", "GuideDecodeFrame", "GuideStopStream")
        # A nonzero pad mask also enables either mouse button, independently of the mask bits.
        cases = ((0x40, "00 41 ff bf", True), (0x40, "00 41 ff df", False),
                 (0x40, "00 12 ff fb", True), (0x40, "00 12 ff f7", True),
                 (0, "00 12 ff fb", False), (0, "00 41 ff bf", False))
        for mask, report, skipped in cases:
            self.calls.clear()
            m.write_bytes(s["g_PadPackets"], bytes.fromhex(report))
            m.write32(s["g_StreamSkipButtons"], mask)
            m.write16(s["g_StreamDone"], 0)
            m.write16(s["g_StreamSkipped"], 0xFFFF)
            self.call(s["GuideStepStream"])
            self.assertEqual(m.read16(s["g_StreamDone"]), int(skipped))
            self.assertEqual(m.read16(s["g_StreamSkipped"]), 1 if skipped else 0xFFFF)
            expected = ["DecDCTin", "DecDCTout", "GuideDecodeFrame"]
            self.assertEqual([name for name, _ in self.calls], expected + (["GuideStopStream"] if skipped else []))

    def test_movie_frame_validation_and_slice_height(self):
        s, m = self.sym, self.mem
        decoder, header, data = s["g_Decoder"], 0x80104000, 0x80104100
        m.write16(s["g_StreamRgb24"], 1)
        m.write32(s["g_StreamBuffer"], 0x80110000)
        m.write32(s["g_StreamEnd"], 75)
        m.write16(s["g_StreamDone"], 0)
        self.call(s["GuideInitDecoder"], decoder, 0, 0, 0, 0)
        self.assertEqual(m.read32(s["g_StreamRing"]), 0x8015E000)

        def fetch(dst, meta, *_):
            m.write32(dst, data)
            m.write32(meta, header)
            return 0

        self.services[s["StGetNext"]] = fetch
        self.stub_calls("StFreeRing")
        m.write_bytes(header + 8, struct.pack("<IIHHII", 74, 2048, 320, 225, 0x1122, 0x3344))
        m.write_bytes(data, struct.pack("<II", 0x1122, 0x3345))
        self.assertEqual(self.call(s["GuideNextFrame"], decoder), 0)
        self.assertEqual([(n, args[0]) for n, args in self.calls], [("StFreeRing", data)])
        self.assertEqual(m.read16(s["g_StreamDone"]), 0)
        m.write32(data + 4, 0x3344)
        m.write32(header + 8, 75)
        self.assertEqual(self.call(s["GuideNextFrame"], decoder), data)
        self.assertEqual(self.call(s["GuideMovieFrame"]), 75)
        self.assertEqual(m.read16(s["g_StreamDone"]), 1)
        self.assertEqual(self.call(s["GuideMovieSkipped"]), 0)
        # Both VRAM pages keep the actual height. Only the MDEC slice rounds up to 16 lines.
        for offset in (20, 28):
            self.assertEqual(struct.unpack("<hh", m.read_bytes(decoder + offset, 4)), (480, 225))
        self.assertEqual(struct.unpack("<hh", m.read_bytes(decoder + 40, 4)), (24, 240))

    def test_movie_last_frame_copied_to_other_page(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideOpenStream", "GuideStreamBusy")
        copies = []
        self.services[s["MoveImage"]] = lambda rect, x, y, *_: copies.append(
            (struct.unpack("<4h", m.read_bytes(rect, 8)), x, y)) or 0
        for rgb24, frames, left, width in ((0, 1, 16, 320), (1, 2, 24, 480)):
            tops = []

            def step(*_):
                tops.append(m.read16(s["g_StreamTop"]))
                m.write16(s["g_StreamDone"], int(len(tops) >= frames))
                return 0

            self.services[s["GuideStepStream"]] = step
            m.write16(s["g_StreamDone"], 0)
            self.call(s["GuideStreamMovie"], 0, 1, 75, 64, rgb24, 0x80110000, 16, 8, 320, 224, 0, 0, 1, 512)
            self.assertEqual(tops, [240, 0][:frames])
            self.assertEqual(copies.pop(), ((left, 8 + 240 * (frames - 1), width, 224), left, 8 + 240 * (2 - frames)))

    def test_stream_position(self):
        s, m = self.sym, self.mem
        pos = s["g_RenderBuffer"]
        for start, sectors, end in ((bytes.fromhex("00021607"), 0, "00021607"), (bytes.fromhex("00597407"), 1, "01000007"),
                                    (bytes.fromhex("09587007"), 160, "10010507")):
            m.write_bytes(pos, start)
            self.call(s["GuideSkipSectors"], pos, sectors)
            self.assertEqual(m.read_bytes(pos, 4).hex(), end)

    def test_stream_input(self):
        s, m = self.sym, self.mem
        packets = s["g_PadPackets"]
        m.write_bytes(packets, bytes.fromhex("00 41 f6 7f"))
        self.assertEqual(self.call(s["GuideReadStreamPad"]), 0x0980)
        m.write_bytes(packets, bytes.fromhex("ff 41 f6 7f"))
        self.assertEqual(self.call(s["GuideReadStreamPad"]), 0)
        m.write_bytes(packets, bytes.fromhex("00 12 ff f7 05 fe"))
        self.assertEqual(self.call(s["GuideReadStreamPad"]), 0)
        self.assertEqual(self.call(s["GuideReadStreamMouse"], 0), 0xFE050008)
        # The driver writes the second packet after 32 bytes, but the film looks for it after 34.
        m.write_bytes(packets + 32, bytes.fromhex("00 00 00 12 ff fb 01 02"))
        self.assertEqual(self.call(s["GuideReadStreamMouse"], 1), 0x02010004)

    def test_sn_entry_initializes_memory_before_main(self):
        class AtMain(Exception):
            pass

        def main(*args):
            raise AtMain

        m = self.mem
        start, end = 0x800BB930, 0x801F68F0
        for address in (start - 4, start, start + 4, end - 4, end):
            m.write32(address, 0x12345678)
        # Only the BIOS heap call and entry to the C program are intercepted.
        cpu = R3000(m, GTE())
        cpu.r[31] = 0x80010000
        heap = []
        services = {0x8003B3C0: lambda *args: heap.append(args[:2]) or 0, self.sym["GuideMain"]: main}
        with self.assertRaises(AtMain):
            cpu.run(self.entry_point, services=services)
        self.assertEqual(heap, [(end + 4, 0x1710)])
        self.assertEqual(cpu.r[28:31], [self.gp, 0x80200000, 0x80200000])
        self.assertEqual(m.read32(start - 4), 0x12345678)
        self.assertEqual(m.read32(start), 0x80010000)  # saved ra
        self.assertEqual(m.read_bytes(start + 4, end - start - 4), bytes(end - start - 4))
        self.assertEqual(m.read32(end), 0x12345678)

    def test_sn_entry_rejects_wrong_relocations(self):
        entries = json.loads((ROOT / "configs/GUIDE/main.json").read_text())["hasm"]
        base, image = next(iter(self.images.items()))
        with self.assertRaisesRegex(ValueError, "layout"):
            check_startup(entries, image, base, self.entry_point + 4, self.sym)
        for offset in (0x3C, 0x84, 0x8C, 0xA0):
            changed = bytearray(image)
            changed[self.entry_point - base + offset] ^= 4
            with self.assertRaisesRegex(ValueError, "SN startup"):
                check_startup(entries, changed, base, self.entry_point, self.sym)

    def test_startup(self):
        s, m = self.sym, self.mem
        # GuideRun passes a null stop callback. Check the loop separately with a bounded run.
        self.services[s["GuideFrameLoop"]] = lambda *args: self.calls.append(("GuideFrameLoop", args)) or 0
        self.services[s["CdReset"]] = lambda *a: self.calls.append(("CdReset", a)) or 1
        self.stub_calls("CdReadyCallback", "CdSyncCallback")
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
        source, root = m.read16(s["g_FileSource"]), m.read32(s["g_FileRoot"])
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
        self.assertEqual([name for name in events if name.startswith("Ss")],
                         ["SsSetMVol", "SsInit", "SsSetTableSize", "SsSetTickMode"])
        self.assertEqual(m.read32(s["g_ReadBank"]), s["GuideReadPendingBank"])
        self.assertEqual(m.read8(s["g_DeferBodyRead"]), 0)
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
        m.write_bytes(entry + 12, struct.pack("<hhhhh", 7, 3, 4, 256, 511))
        m.write32(entry + 36, data)
        m.write32(data + 8, 64)
        # A one-frame animation with a single sprite. Entry overrides set its texture and CLUT.
        m.write_bytes(data + 64, struct.pack("<IHHHBBhhI", 0, 1, 1, 0, 2, 0, 0, 0, 1))
        command(0, 1)
        self.assertEqual(m.read32(second), data + 64)
        self.assertEqual(m.read32(second + 252), s["GuideAdvanceAnim"])
        sprite = data + 64 + 20 + 8
        self.assertEqual(m.read16(sprite + 12), 7)
        self.assertEqual(struct.unpack("<hh", m.read_bytes(sprite + 16, 4)), (256, 511))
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

    def test_cursor_mouse_threshold_and_shared_latch(self):
        s, m = self.sym, self.mem
        cursor = s["g_Cursor"]
        self.call(s["GuideSetCursorBounds"], cursor, 0, (200 << 16) | 300)
        self.call(s["GuideSetCursorStep"], cursor, 32, 16)
        self.call(s["GuideSetCursorPos"], cursor, 50, 50)
        m.write32(cursor, 1)
        m.write32(s["g_PreviousCursorInput"], 0)

        def poll(port, dx, dy, buttons, edges):
            packet = ((dy & 255) << 24) | ((dx & 255) << 16) | buttons
            m.write32(s[f"g_Mouse{port}"], packet)
            m.write32(s[f"g_MouseInput{port}"], edges)
            self.call(s["GuidePollCursor"], cursor, port)
            return m.read16(s[f"g_Pad{port}"]), m.read16(s[f"g_Input{port}"])

        # At exactly eight pixels there is no D-pad event. Negative deltas round toward zero.
        self.assertEqual(poll(1, 8, -17, 8, 8), (0x20, 0x20))
        self.assertEqual(m.read_bytes(cursor + 4, 4), struct.pack("<hh", 58, 42))
        # Once either axis passes eight, both signs contribute to the synthetic pad state.
        self.assertEqual(poll(1, -9, 2, 12, 4), (0xC060, 0xC040))
        self.assertEqual(m.read_bytes(cursor + 4, 4), struct.pack("<hh", 49, 43))
        m.write16(s["g_Input2"], 0x1234)
        self.assertEqual(poll(2, -9, 2, 12, 4), (0xC060, 0x1234))
        self.assertEqual(poll(2, 0, 0, 12, 12), (0x60, 0x60))

    def test_cursor_pad_fallback_and_clipping(self):
        s, m = self.sym, self.mem
        cursor = s["g_Cursor"]
        self.call(s["GuideSetCursorBounds"], cursor, (10 << 16) | 5, (40 << 16) | 50)
        self.call(s["GuideSetCursorPos"], cursor, 16, 44)
        self.call(s["GuideSetCursorHotspot"], cursor, 3, 4)
        m.write32(cursor, 0)
        m.write32(s["g_Mouse2"], 0)
        m.write32(s["g_MouseInput2"], 0)
        # Even on port two, the first pad moves the cursor. A shoulder button quadruples the step.
        m.write16(s["g_Pad1"], 0xC001)
        m.write16(s["g_Pad2"], 0x3000)
        self.call(s["GuidePollCursor"], cursor, 2)
        self.assertEqual(m.read_bytes(cursor + 4, 4), struct.pack("<hh", 5, 50))
        self.assertEqual((m.read16(s["g_CursorDrawX"]), m.read16(s["g_CursorDrawY"])), (2, 46))
        m.write16(s["g_Pad1"], 0x3000)
        self.call(s["GuidePollCursor"], cursor, 2)
        self.assertEqual(m.read_bytes(cursor + 4, 4), struct.pack("<hh", 9, 48))

    def test_cursor_entry_animations(self):
        s, m = self.sym, self.mem
        anim, data = 0x80104000, 0x80105000
        # The two GuideListEntry records use different update callbacks on the same cursor.
        loop, click = 0x800A0844, 0x8009F244
        self.assertEqual(m.read32(loop + 28), s["GuideLoopCursorEntry"])
        self.assertEqual(m.read32(click + 28), s["GuideClickCursorEntry"])
        m.write_bytes(data, struct.pack("<IHH", 0, 1, 3) + struct.pack("<HBBhh", 0, 12, 0, 0, 0) * 3)
        m.write32(data + 32, 0)
        self.call(s["GuideInitAnim"], anim, data)
        self.call(s["GuideSetCursorHotspot"], s["g_Cursor"], 3, 4)
        self.call(s["GuideSetCursorPos"], s["g_Cursor"], 75, 96)
        m.write16(s["g_PageFlags"], 1)
        self.call(m.read32(loop + 28), loop, anim)
        self.assertEqual(m.read_bytes(anim + 218, 4), struct.pack("<hh", 72, 92))
        self.assertEqual((m.read16(anim + 228), m.read16(anim + 230)), (128, 1))
        m.write16(s["g_PageFlags"], 2)
        self.call(m.read32(loop + 28), loop, anim)
        self.assertEqual((m.read16(anim + 224), m.read16(anim + 228)), (1, 0))
        self.call(m.read32(click + 28), click, anim)
        self.assertEqual(m.read32(s["g_CursorTicks"]), 0)

        # A second press cannot restart the click. Tick nine returns to the idle frame.
        m.write16(s["g_PageFlags"], 1)
        for tick in range(1, 10):
            m.write16(s["g_Input1"], 0x20 if tick in (1, 4) else 0)
            self.call(m.read32(click + 28), click, anim)
            self.assertEqual(m.read16(anim + 214), 2 if tick < 9 else 0)
            self.assertEqual(m.read32(s["g_CursorTicks"]), tick % 9)
        self.assertEqual((m.read16(anim + 224), m.read16(anim + 228)), (0, 128))

    def test_cursor_display_bounds_and_hotspot(self):
        s, m = self.sym, self.mem
        cursor = s["g_Cursor"]

        def display(env, *_):
            m.write_bytes(env, struct.pack("<4h", 0, 240, 512, 240))
            return env

        self.services[s["GetDispEnv"]] = display
        self.call(s["GuideInitScreenCursor"], cursor, 1, 256, 120, 32, 24)
        self.assertEqual(struct.unpack("<I12hII", m.read_bytes(cursor, 36)),
                         (1, 256, 120, 0, 0, 32, 24, 0, 0, 512, 240, 32, 32, 0, 0))
        self.assertEqual((m.read16(s["g_CursorDrawX"]), m.read16(s["g_CursorDrawY"])), (256, 120))
        self.call(s["GuideInitCursor"], cursor, 1, 256, 120, 32, 24, 3, 16)
        self.assertEqual(struct.unpack("<I12hII", m.read_bytes(cursor, 36)),
                         (1, 256, 120, 3, 16, 32, 24, 3, 24, 480, 200, 32, 32, 0, 0))
        self.assertEqual((m.read16(s["g_CursorDrawX"]), m.read16(s["g_CursorDrawY"])), (253, 104))
        self.call(s["GuideSetCursorStep"], cursor, 16, 24)
        self.assertEqual(m.read_bytes(cursor + 24, 4), struct.pack("<hh", 16, 24))
        self.call(s["GuideSetCursorBounds"], cursor, 0x000B0007, 0x006400C8)
        self.assertEqual(m.read_bytes(cursor + 16, 8), struct.pack("<4h", 7, 11, 200, 100))
        # Reversed corners give positive extents but do not move the origin.
        self.call(s["GuideSetCursorCorners"], cursor, 40, 30, 12, 9)
        self.assertEqual(m.read_bytes(cursor + 16, 8), struct.pack("<4h", 40, 30, 28, 21))

    def test_cursor_selection_and_input_type(self):
        s, m = self.sym, self.mem
        cursor, points = s["g_Cursor"], 0x80104000
        self.call(s["GuideSetCursorHotspot"], cursor, 3, 4)
        m.write_bytes(points - 4, struct.pack("<6h", 20, 30, 40, 50, 60, 70))
        self.call(s["GuideSetCursorPoints"], cursor, points, 2)
        # Index 2 is ignored. Index -1 reads the preceding point on the disc.
        for index, x, y in ((1, 60, 70), (2, 60, 70), (0xFFFFFFFF, 20, 30)):
            self.call(s["GuideUpdateCursor"], cursor, index)
            self.assertEqual(m.read_bytes(cursor + 4, 4), struct.pack("<hh", x, y))
            self.assertEqual((m.read16(s["g_CursorDrawX"]), m.read16(s["g_CursorDrawY"])), (x - 3, y - 4))
        for port, status, device, expected in ((0, 0, 0x41, 4), (1, 0, 0x12, 1), (1, 0xFF, 0x12, 0)):
            m.write_bytes(s["g_PadPackets"] + port * 32, bytes([status, device]))
            self.assertEqual(self.call(s["GuideInputType"], port), expected)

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
            self.assertEqual(self.call(s["GuideIsResuming"]), int(offset == 0))
            self.assertEqual(m.read8(block), 0x77 if offset == 0 else ord("!"))
            self.assertEqual(self.call(s["GuideRequestedPage"]), 0 if offset else s["g_OpeningPage"])
            self.assertEqual(self.calls, [])

    def test_resume_field_limit(self):
        s, m = self.sym, self.mem
        for count, stored in ((0, 0), (16, 16), (17, 16), (-1, 0xFFFFFFFF)):
            with self.subTest(count=count):
                fields = 0x801F9000 + count * 4
                self.call(s["GuideSetResumeFields"], count & 0xFFFFFFFF, fields)
                self.assertEqual(m.read32(s["g_ResumeCount"]), stored)
                self.assertEqual(m.read32(s["g_ResumeFields"]), fields)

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
        self.call(s["GuideSetResumeFields"], 2, fields)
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

    def test_monster_highlight_and_back_hit(self):
        s, m = self.sym, self.mem
        for mode, row, expected in ((0, 3, (-240, 3 * 14 - 76, 104, 14)),
                                    (2, 4, (-232, 4 * 14 - 88, 160, 14)),
                                    (3, 2, (-232, 2 * 14 - 88, 144, 14))):
            m.write32(s["g_MonsterMode"], mode)
            self.call(s["GuideSetMonsterHighlight"], row)
            box = struct.unpack("<2i4h3B", m.read_bytes(s["g_MenuHighlight"], 19))
            self.assertEqual(box, (1, 0, *expected, 0, 128, 0))

        for x, y, buttons, expected in ((30, 11, 0x0020, 1),
                                        (66, 21, 0x0800, 1),
                                        (29, 11, 0x08A0, 0),
                                        (67, 11, 0x08A0, 0),
                                        (40, 22, 0x08A0, 0),
                                        (40, 15, 0x0040, 0)):
            m.write16(s["g_Cursor"] + 4, x)
            m.write16(s["g_Cursor"] + 6, y)
            m.write16(s["g_Input1"], buttons)
            self.assertEqual(self.call(s["GuideHitTestBack"]), expected)

    def test_window_opens_and_closes_in_steps(self):
        s, m = self.sym, self.mem
        slot, size = s["g_SpriteSlots"], 132
        text = lambda a: m.read_bytes(a, 64).split(b"\0")[0]
        self.services[s["memset"]] = lambda dst, val, n, *_: m.write_bytes(dst, bytes([val & 0xFF]) * n) or dst
        self.services[s["strcmp"]] = lambda a, b, *_: int(text(a) != text(b))
        self.stub_calls("GuideSortLine", "GuideDrawBorder")
        rect = lambda: struct.unpack("<2h2H", m.read_bytes(slot + 16, 8))

        self.call(s["GuideInitSprites"], 3)
        spec = 0x80110000
        m.write_bytes(spec, bytes(size))
        # An opening flat pane of 160 x 64 pixels at 100, 50, with a double line around it
        m.write_bytes(spec + 8, struct.pack("<2hI2h2H", 0x41, 0, 0, 100, 50, 160, 64))
        self.assertEqual(self.call(s["GuideCreateSprite"], spec), 0)
        self.assertEqual(self.call(s["GuideSelectedSprite"]), 0)
        self.assertEqual(self.call(s["GuideSpriteOpening"], 0), 1)
        # It starts in the middle and grows by an eighth of the size in every frame.
        # Both initial coordinates use half the width. The final step snaps to the target.
        self.assertEqual(rect(), (100 - 256 + 80, 50 - 120 + 80, 0, 0))
        self.call(s["GuideDrawSprites"])
        self.assertEqual(rect()[2:], (20, 8))
        self.assertEqual([name for name, _ in self.calls].count("GuideSortLine"), 8)
        for _ in range(7):
            self.call(s["GuideDrawSprites"])
        self.assertEqual(rect(), (100 - 256, 50 - 120, 160, 64))
        self.assertEqual(self.call(s["GuideSpriteOpening"], 0), 0)

        # Without a closing flag the slot is free at once. With one it shrinks first.
        self.assertEqual(self.call(s["GuideCreateSprite"], spec), 1)
        self.assertEqual(self.call(s["GuideSelectSprite"], 0), 0)
        self.assertEqual(self.call(s["GuideSelectedSprite"]), 0)
        # A free slot cannot be selected and leaves the selection alone.
        self.assertEqual(self.call(s["GuideSelectSprite"], 2), 0xFFFFFFFF)
        self.assertEqual(self.call(s["GuideSelectedSprite"]), 0)
        self.assertEqual(self.call(s["GuideSelectSprite"], 1), 0)
        self.assertEqual(self.call(s["GuideSelectedSprite"]), 1)
        self.call(s["GuideFreeSprite"], 1)
        self.assertEqual(m.read_bytes(slot + size, size), bytes(size))
        m.write16(slot + 8, m.read16(slot + 8) | 2)
        self.call(s["GuideFreeSprite"], 0)
        self.assertEqual(self.call(s["GuideSpriteClosing"], 0), 1)
        for _ in range(9):
            self.call(s["GuideDrawSprites"])
        self.assertEqual(m.read_bytes(slot, size), bytes(size))

    def test_gallery_zoom_uses_shared_wipe_buffer(self):
        s, m = self.sym, self.mem
        rects, buffer = 0x80104000, 0x80110000
        self.stub_calls("malloc", "free")
        self.call(s["GuideInitWipeBuffers"], buffer)
        m.write_bytes(rects, struct.pack("<8h", 0, 0, 512, 240, 128, 80, 256, 120))
        self.call(s["GuideBeginZoom"], rects)
        self.call(s["GuideStartGrow"], 4, 1)
        # Both halves of the incoming image pivot around the same point on the screen.
        for half in range(2):
            sprite = buffer + 36 * (2 + half)
            self.assertEqual(struct.unpack("<4hH", m.read_bytes(sprite + 4, 10)),
                             (-128, -40, 256, 240, 24 + 4 * half))
            self.assertEqual(struct.unpack("<2h", m.read_bytes(sprite + 24, 4)), (128 - 256 * half, 80))
        for scale in (2560, 3072, 3584):
            self.call(s["GuideUpdateGrow"])
            for half in range(2):
                size = buffer + 36 * (2 + half) + 28
                self.assertEqual(struct.unpack("<hh", m.read_bytes(size, 4)),
                                 (scale * 511 // 512, scale * 239 // 240))
        self.call(s["GuideUpdateGrow"])
        self.assertEqual(self.call(s["GuideGrowRunning"]), 1)
        self.call(s["GuideUpdateGrow"])
        self.assertEqual(self.call(s["GuideGrowRunning"]), 0)
        self.assertEqual(m.read32(s["g_Wipe2D"]), buffer)
        self.assertEqual(m.read32(s["g_Wipe3D"]), buffer)
        self.assertFalse(any(name in ("malloc", "free") for name, _ in self.calls))

    def test_fade_wipe_covers_and_uncovers(self):
        s, m = self.sym, self.mem
        sprites = 0x80110000
        self.services[s["malloc"]] = lambda *_: sprites
        self.stub_calls("free", "GsSortSprite", "GuideDrawBorder")
        level = lambda i: m.read_bytes(sprites + 36 * i + 20, 3)
        m.write16(s["g_WipeState"], 0xFFFF)
        m.write32(s["g_Wipe3D"], 0)
        self.call(s["GuideStartFade"], 8, 255, 128, 0)
        for time in range(1, 5):
            self.call(s["GuideUpdateFade"])
            self.assertEqual(level(0), bytes([128 - time * 32]) * 3)
            self.assertEqual(level(1), level(0))
        self.assertEqual(m.read_bytes(s["g_FadeBox"] + 12, 3), bytes([255, 128, 0]))
        for _ in range(6):
            self.assertEqual(self.call(s["GuideFadeRunning"]), 1)
            self.call(s["GuideUpdateFade"])
        self.assertEqual(self.call(s["GuideFadeRunning"]), 0)
        self.assertEqual(level(2), bytes([128] * 3))
        self.assertEqual([args[0] for name, args in self.calls if name == "free"], [sprites])
        self.assertEqual(m.read32(s["g_Wipe2D"]), 0)
        self.assertEqual(m.read16(s["g_WipeState"]), 0xFFFF)

    def test_monster_loader_and_sort_navigation(self):
        s, m = self.sym, self.mem
        # Stub window and C string helpers so GuideLoadMonsterData runs without full window graphics.
        for name in ("GuideCloseWindow", "GuideOpenWindow", "GuideResetWindow", "GuideUpdateWindow",
                     "GuideCreateSprite", "GuideReadArchiveSync", "GuideOpenArchive", "GuideSeekFile", "GuideCloseFile"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val & 0xFF]) * size) or dst
        self.services[s["strcpy"]] = lambda dst, src, *_: m.write_bytes(dst, m.read_bytes(src, 64).split(b"\0")[0] + b"\0") or dst

        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_MenuSelection"], 2)
        m.write32(s["g_MonsterSort"], 4)
        m.write32(s["g_MonsterArea"], 12)
        self.call(s["GuideLoadMonsterData"])

        seeks = [args[0] for name, args in self.calls if name == "GuideSeekFile"]
        reads = [args[:2] for name, args in self.calls if name == "GuideReadArchiveSync"]
        self.assertEqual(seeks, [0, 0xB000, 0xB800, 0xC000, 0xC800, 0xD000, 0xD800, 0xE000])
        self.assertEqual(reads[0], (s["g_BankBody"], 0xA716))
        self.assertEqual(reads[1], (s["g_AreaDataBuf"], 805))
        self.assertEqual([dst for dst, _ in reads[2:]], [s["g_AreaDataBuf"] + 0x1000 + i * 0x800 for i in range(6)])
        self.assertEqual(m.read32(s["g_Monsters"]), s["g_BankBody"])
        self.assertEqual(m.read32(s["g_AreaNames"]), s["g_AreaDataBuf"])
        self.assertEqual(m.read32(s["g_MonsterState"]), 1)
        self.assertEqual(m.read32(s["g_MonsterSort"]), 0)
        self.assertEqual(m.read32(s["g_MonsterArea"]), 0)

        # Navigate sort tabs right, clamp at 5, then confirm and back out.
        self.services[s["GuideUpdateSortInput"]] = lambda *_: 1
        self.services[s["GuideInputType"]] = lambda *_: 4
        m.write32(s["g_MonsterPad"], 0)
        m.write32(s["g_MonsterSort"], 4)
        m.write16(s["g_Input1"], 0x2000)
        self.calls.clear()
        self.call(s["GuideUpdateMonsterSort"])
        self.assertEqual(m.read32(s["g_MonsterSort"]), 5)
        self.assertEqual(struct.unpack("<4h", m.read_bytes(s["g_Highlights"] + 8, 8)), (5 * 64 - 128, -76, 56, 14))
        self.assertEqual(m.read_bytes(s["g_Cursor"] + 4, 4), struct.pack("<hh", 5 * 64 + 168, 37))

        m.write16(s["g_Input1"], 0x0040)
        self.call(s["GuideUpdateMonsterSort"])
        self.assertEqual(m.read32(s["g_MonsterState"]), 127)
        self.assertEqual(m.read32(s["g_MonsterSubstate"]), 0)

    def test_reverb_switches(self):
        s = self.sym
        self.stub_calls("SpuSetReverb")
        self.call(s["SsUtReverbOff"])
        self.call(s["SsUtReverbOn"])
        self.assertEqual([(n, args[0]) for n, args in self.calls], [("SpuSetReverb", 0), ("SpuSetReverb", 1)])

    def test_monster_page_numbers(self):
        s, m = self.sym, self.mem
        text = s["g_MonsterPageNumber"]
        for kind, total in enumerate((3, 5, 15, 4, 2)):
            for page in range(total):
                self.call(s["GuideFormatPageNumber"], page, kind)
                self.assertEqual(m.read_bytes(text, 6), f"{page + 1:02}/{total:02}\0".encode())
        # Unknown lists stop immediately after the slash.
        self.call(s["GuideFormatPageNumber"], 0, 5)
        self.assertEqual(m.read_bytes(text, 4), b"01/\0")

    def test_monster_page_and_area_formatting(self):
        s, m = self.sym, self.mem
        records, areas, _ = monster_tables(self.resources["TEXT/MLIST.LPK"])
        m.write32(s["g_Monsters"], 0x8017FE90)
        m.write_bytes(0x8017FE90, records)
        m.write32(s["g_AreaNames"], 0x801B4E90)
        m.write_bytes(0x801B4E90, areas)

        def cstr(addr):
            out = bytearray()
            while (b := m.read8(addr)) != 0:
                out.append(b)
                addr += 1
            return bytes(out)

        def do_strcpy(dst, src, *_):
            data = cstr(src)
            m.write_bytes(dst, data + b"\0")
            return dst

        def do_strcat(dst, src, *_):
            end = dst + len(cstr(dst))
            m.write_bytes(end, cstr(src) + b"\0")
            return dst

        for name in ("GuideCloseWindow", "GuideOpenWindow", "GuideResetWindow"):
            self.services[s[name]] = lambda *args, n=name: self.calls.append((n, args)) or 0
        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val & 0xFF]) * size) or dst
        self.services[s["strcpy"]] = do_strcpy
        self.services[s["strcat"]] = do_strcat
        self.services[s["strlen"]] = lambda ptr, *_: len(cstr(ptr))

        # Area page 0 includes the special override for area 9; page 3 includes area 69 and clamps cursor at 74.
        m.write32(s["g_AreaPage"], 0)
        m.write32(s["g_MonsterArea"], 0)
        self.call(s["GuideFormatAreaPage"], 0)
        page0 = cstr(s["g_MonsterTextBuf"]).decode("cp932")
        self.assertIn("@グﾗｽﾗﾝ@ドｴﾘｱ(湿地帯)", page0)

        m.write32(s["g_AreaPage"], 2)
        m.write32(s["g_MonsterArea"], 59)
        self.call(s["GuideFormatAreaPage"], 2)
        self.assertEqual(m.read32(s["g_AreaPage"]), 3)
        self.assertEqual(m.read32(s["g_MonsterArea"]), 74)
        self.assertEqual(cstr(s["g_MonsterPageNumber"]), b"04/04")
        page3 = cstr(s["g_MonsterTextBuf"]).decode("cp932")
        self.assertIn("魔晄ｷｬﾉﾝ(ｼｽﾀｰﾚｲ)", page3)

        # Monster list formatting for area 54 (神羅屋敷) includes record 49 (ギロフェルゴ).
        m.write32(s["g_MonsterSort"], 0)
        m.write32(s["g_MonsterArea"], 54)
        self.call(s["GuideListMonsters"])
        self.call(s["GuideFormatAreaMonsters"])
        area54 = cstr(s["g_MonsterTextBuf"]).decode("cp932")
        self.assertIn("ギロフェルゴ", area54)

        # Monster page advance from page 13 to page 14 clamps cursor and renders final 16 monsters.
        m.write32(s["g_MonsterSort"], 1)
        m.write32(s["g_MonsterReverse"], 0)
        self.call(s["GuideListMonsters"])
        m.write32(s["g_MonsterPage"], 13)
        m.write32(s["g_MonsterCursor"], 279)
        self.call(s["GuideFormatMonsterPage"], 2)
        self.assertEqual(m.read32(s["g_MonsterPage"]), 14)
        self.assertEqual(m.read32(s["g_MonsterCursor"]), 280)
        self.assertEqual(cstr(s["g_MonsterPageNumber"]), b"15/15")
        self.assertEqual(cstr(s["g_MonsterTextBuf"]).count(b"\n"), 8)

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

    def test_plain_sprite_packet(self):
        s, m = self.sym, self.mem
        self.use_display()
        sprite, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write16(s["g_DrawOffsetX"], 256)
        m.write16(s["g_DrawOffsetY"], 120)

        def draw(attribute, width=32, scale=4096):
            m.write_bytes(sprite, struct.pack("<I2h3H2B2h3Bx4hi", attribute, 10, -20, width, 16, 0x1B, 5, 6, 320, 481,
                                              1, 2, 3, 16, 8, scale, 4096, 0))
            m.write32(s["g_PacketCursor"], packet)
            self.call(s["GsSortSprite"], sprite, table, 5)
            return m.read32(s["g_PacketCursor"]) - packet

        self.assertEqual(draw(0x80000000), 0)
        self.assertEqual(draw(0, width=0), 0)
        # Bit 27 bypasses scaling. Bits 6, 24, 28 and 30 select the texture and blending modes.
        for attribute, scale, mode, code in ((0, 4096, 0xE100021B, 0x64), (0x59000040, 2048, 0xE10002BB, 0x67)):
            self.assertEqual(draw(attribute, scale=scale), 24)
            self.assertEqual(m.read32(packet + 4), mode)
            self.assertEqual(m.read32(packet + 8), code << 24 | 0x030201)
            self.assertEqual(struct.unpack("<2h", m.read_bytes(packet + 12, 4)), (250, 92))
            self.assertEqual(m.read32(packet + 16), 481 << 22 | 320 >> 4 << 16 | 6 << 8 | 5)
            self.assertEqual(struct.unpack("<2H", m.read_bytes(packet + 20, 4)), (32, 16))
            self.assertEqual(m.read8(packet + 3), 5)

    def test_fast_sprite_uses_top_left_and_links_directly(self):
        s, m = self.sym, self.mem
        sprite, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write16(s["g_DrawOffsetX"], 256)
        m.write16(s["g_DrawOffsetY"], 120)
        m.write32(s["g_PacketCursor"], packet)
        m.write32(tags + 4, 0x00FFFFFF)
        # Flip, center, scale and rotation are ignored. Both corners are above and left of the screen.
        m.write_bytes(sprite, struct.pack("<I2h3H2B2h3Bx4hi", 0x40C00040, -300, -150, 32, 16, 0x1B, 5, 6,
                                          320, 481, 1, 2, 3, 16, 8, 2048, 4096, 90 * 4096))
        self.call(s["GsSortFastSprite"], sprite, table, 3)
        self.assertEqual(struct.unpack("<3I2hI2H", m.read_bytes(packet, 24)),
                         (0x05FFFFFF, 0xE100021B, 0x67030201, -44, -30, 0x78540605, 32, 16))
        self.assertEqual(m.read32(tags + 4), packet & 0xFFFFFF)
        self.call(s["GsSortFastSprite"], sprite, table, 3)
        self.assertEqual(m.read32(packet + 24), 0x05000000 | (packet & 0xFFFFFF))
        self.assertEqual(m.read32(tags + 4), (packet + 24) & 0xFFFFFF)
        for attribute, width, height in ((0x80000000, 32, 16), (0, 0, 16), (0, 32, 0)):
            m.write32(sprite, attribute)
            m.write16(sprite + 8, width)
            m.write16(sprite + 10, height)
            self.call(s["GsSortFastSprite"], sprite, table, 3)
        self.assertEqual(m.read32(s["g_PacketCursor"]), packet + 48)
        self.assertEqual(m.read32(tags + 4), (packet + 24) & 0xFFFFFF)
        self.assertEqual(self.calls, [])

    def test_transformed_sprite_packet(self):
        s, m = self.sym, self.mem
        self.use_display()
        sprite, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        self.write_matrix(s["g_IdentityMatrix"], IDENTITY)
        gte = GTE()
        gte.write_cr(24, 256 << 16)
        gte.write_cr(25, 120 << 16)
        gte.write_cr(26, 512)

        def draw(attribute=0, sx=4096, sy=4096, degrees=0):
            m.write_bytes(sprite, struct.pack("<I2h3H2B2h3Bx4hi", attribute, 10, -20, 32, 16, 0x1B, 5, 6, 320, 481,
                                              1, 2, 3, 16, 8, sx, sy, degrees * 4096))
            m.write32(tags + 12, 0x00FFFFFF)
            m.write32(s["g_PacketCursor"], packet)
            self.call(s["GsSortSprite"], sprite, table, 5, gte=gte)
            self.assertEqual(m.read32(s["g_PacketCursor"]), packet + 40)
            self.assertEqual(m.read32(tags + 12), packet & 0xFFFFFF)
            self.assertEqual(m.read32(packet), 0x09FFFFFF)
            return [struct.unpack("<hh", m.read_bytes(packet + 8 + 8 * i, 4)) for i in range(4)]

        # Flips reverse the inclusive texture coordinates while preserving the four screen positions.
        self.assertEqual(draw(0xC00000), [(250, 92), (282, 92), (250, 108), (282, 108)])
        self.assertEqual(m.read32(packet + 4), 0x2C030201)
        self.assertEqual([m.read32(packet + 12 + 8 * i) for i in range(4)],
                         [0x78541524, 0x001B1505, 0x0624, 0x0605])
        # Projection keeps the pivot at (266, 100) through scaling and either direction of rotation.
        self.assertEqual(draw(sx=2048, sy=8192), [(258, 84), (274, 84), (258, 116), (274, 116)])
        self.assertEqual(draw(degrees=90), [(274, 84), (274, 116), (258, 84), (258, 116)])
        self.assertEqual(draw(0x40000040, degrees=-90), [(258, 116), (258, 84), (274, 116), (274, 84)])
        self.assertEqual(m.read32(packet + 4), 0x2F030201)

    def test_polygon_packet_layouts(self):
        s, m = self.sym, self.mem
        self.use_display()
        source, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write16(s["g_DrawOffsetX"], 256)
        m.write16(s["g_DrawOffsetY"], 120)
        # Flat and Gouraud triangles and quads, with and without texture words.
        for code in range(0x20, 0x40, 4):
            before, after = bytearray(), bytearray()
            for i in range(4 if code & 8 else 3):
                if not i or code & 16:
                    rgb = bytes([11 + i, 22, 33, code if not i else 0])
                    before.extend(rgb)
                    after.extend(rgb)
                x, y = 12 * i - 200, 19 * i - 80
                before.extend(struct.pack("<hh", x, y))
                after.extend(struct.pack("<hh", x + 256, y + 120))
                if code & 4:
                    uv = struct.pack("<BBH", i, i + 1, 0x1234 + i)
                    before.extend(uv)
                    after.extend(uv)
            m.write_bytes(source + 4, before)
            m.write32(tags, 0x07123456)
            m.write32(s["g_PacketCursor"], packet)
            self.call(s["GuideSortPrimitive"], source, table, 2)
            self.assertEqual(m.read_bytes(packet + 4, len(after)), bytes(after), hex(code))
            self.assertEqual(m.read32(packet), (len(after) // 4 << 24) | 0x123456)
            self.assertEqual(m.read32(tags), packet & 0xFFFFFF)
            self.assertEqual(m.read32(s["g_PacketCursor"]), packet + 4 + len(after))

    def test_border_packet(self):
        s, m = self.sym, self.mem
        self.use_display()
        border, table, tags, packet = 0x80100000, 0x80100100, 0x80100200, 0x80101000
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write_bytes(s["g_DrawOffsetX"], struct.pack("<2h", 256, 120))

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

    def test_guide_draw_environment_height_limits(self):
        s, m = self.sym, self.mem
        env = 0x80104000
        self.services.pop(s["SetDefDrawEnv"])
        for video, limit in ((0, 256), (1, 288)):
            self.services[s["GetVideoMode"]] = lambda *_, mode=video: mode
            for height in (limit, limit + 1):
                m.write_bytes(env, bytes([0xFF]) * 88)
                self.assertEqual(self.call(s["SetDefDrawEnv"], env, 12, 24, 320, height), env)
                self.assertEqual(struct.unpack("<6h", m.read_bytes(env, 12)), (12, 24, 320, height, 12, 24))
                self.assertEqual(m.read_bytes(env + 12, 8), bytes(8))
                self.assertEqual(m.read_bytes(env + 22, 6), bytes([1, int(height <= limit), 0, 0, 0, 0]))

    def test_guide_draw_tpage_by_gpu_type(self):
        s, m = self.sym, self.mem
        packet = 0x80104000
        for gpu, mask, dither, draw in ((0, 0x9FF, 0x200, 0x400), (1, 0x27FF, 0x800, 0x1000),
                                        (2, 0x27FF, 0x800, 0x1000), (3, 0x9FF, 0x200, 0x400)):
            self.services[s["GetGraphType"]] = lambda *_, kind=gpu: kind
            for dfe, dtd in ((0, 0), (1, 0), (0, 1), (1, 1)):
                m.write32(packet, 0xFF123456)
                self.call(s["SetDrawTPage"], packet, dfe, dtd, 0xFFFF)
                self.assertEqual(m.read32(packet), 0x01123456)
                self.assertEqual(m.read32(packet + 4), 0xE1000000 | mask | (dfe * draw) | (dtd * dither))

    def test_guide_draw_load_overflow_writes_the_tag(self):
        s, m = self.sym, self.mem
        packet, rect = 0x80104000, 0x80104100
        # The command holds at most 12 words of pixels. An oversized upload sets length to zero,
        # so the original trailing cache-clear command lands on the tag itself.
        for width, length in ((1, 5), (23, 16), (24, 16), (25, 0)):
            m.write_bytes(rect, struct.pack("<4h", 64, 32, width, 1))
            m.write32(packet, 0xFF123456)
            self.call(s["SetDrawLoad"], packet, rect)
            self.assertEqual(m.read32(packet + 4), 0xA0000000)
            self.assertEqual(m.read_bytes(packet + 8, 8), m.read_bytes(rect, 8))
            if length:
                self.assertEqual(m.read32(packet), (length << 24) | 0x123456)
            self.assertEqual(m.read32(packet + length * 4), 0x01000000)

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
            m.write32(s["g_DrawOffsetX"], 0x12345678)
            self.calls.clear()
            self.call(s["GsSetDrawBuffOffset"])
            self.assertEqual(struct.unpack("<2h", m.read_bytes(env + 8, 4)), (256 + x, 120 + y))
            self.assertEqual(m.read32(s["g_DrawOffsetX"]), 0)
            self.assertEqual([(name, args[0]) for name, args in self.calls], [("PutDrawEnv", env)])
            # With the offset in the geometry engine, the other buffer's position applies.
            m.write16(s["g_ProjectionOffset"], 0)
            self.calls.clear()
            self.call(s["GsSetDrawBuffOffset"])
            other = (256 + 32 - x, 120 + 240 - y)
            self.assertEqual([(name, args[:2]) for name, args in self.calls], [("SetGeomOffset", other)])
            self.assertEqual(struct.unpack("<2h", m.read_bytes(s["g_DrawOffsetX"], 4)), other)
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
        m.write_bytes(0x80103080, struct.pack("<IHHHBBhhI", 0, 1, 1, 0, 1, 0, 0, 0, 1))
        self.call(s["GuideLoadPage"], b, 1)
        logged = {name: args for name, args in self.calls}
        self.assertEqual(m.read32(item), 0x80103080)
        self.assertEqual(m.read32(item + 4), 0x80103090)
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

    def test_monster_image_lookup_and_paging(self):
        s, m = self.sym, self.mem
        self.services[s["GuideUpdateWindow"]] = lambda *args: self.calls.append(("GuideUpdateWindow", args)) or 0
        self.services[s["GuideInputType"]] = lambda *_: 4
        self.stub_calls("GuideOpenArchive", "GuideSeekFile", "GuideCloseFile")
        # Point cursor outside the list grid and clear inputs so GuideUpdatePagedMonsters loads the preview.
        m.write16(s["g_Cursor"] + 4, 0)
        m.write16(s["g_Cursor"] + 6, 0)
        m.write16(s["g_Input1"], 0)
        m.write32(s["g_MonsterPad"], 0)
        m.write32(s["g_MonsterPage"], 2)
        for monster_id, expected_offset in ((48, 0x156800), (49, 0x15F000)):
            self.calls.clear()
            m.write16(s["g_MonsterList"] + 48 * 2, monster_id)
            m.write32(s["g_MonsterCursor"], 48)
            m.write8(s["g_FileOpen"], 0)
            self.call(s["GuideUpdatePagedMonsters"])
            seeks = [args[0] for name, args in self.calls if name == "GuideSeekFile"]
            self.assertEqual(seeks, [expected_offset])
            self.assertEqual(m.read8(s["g_FileOpen"]), 1)

        # R1 advances to the next page request (state 255, substate 2) and snaps cursor to 282, 15.
        m.write16(s["g_Input1"], 8)
        m.write32(s["g_MonsterPage"], 2)
        self.calls.clear()
        self.call(s["GuideUpdatePagedMonsters"])
        self.assertEqual(m.read32(s["g_MonsterState"]), 255)
        self.assertEqual(m.read32(s["g_MonsterSubstate"]), 2)
        self.assertEqual(m.read_bytes(s["g_Cursor"] + 4, 4), struct.pack("<hh", 282, 15))

    def test_stationary_area_cursor_returns_previous_y(self):
        s, m = self.sym, self.mem
        m.write32(s["g_MonsterCount"], 8)
        m.write32(s["g_MonsterScroll"], 7)
        m.write32(s["g_PrevCursorX"], 132)
        m.write32(s["g_PrevCursorY"], 35)
        m.write16(s["g_Cursor"] + 4, 132)
        m.write16(s["g_Cursor"] + 6, 35)
        m.write16(s["g_Input1"], 0)
        self.assertEqual(self.call(s["GuideUpdateAreaMonsterInput"]), 35)
        self.assertEqual(m.read32(s["g_MonsterScroll"]), 7)

    def test_monster_mouse_hit_tests_and_preparation(self):
        s, m = self.sym, self.mem
        m.write32(s["g_PrevCursorX"], 0)
        m.write32(s["g_PrevCursorY"], 0)
        m.write16(s["g_Input1"], 0)

        # Sort tab hit-test: x = 130 + 3 * 64 + 10 -> sort 3.
        m.write16(s["g_Cursor"] + 4, 130 + 3 * 64 + 10)
        m.write16(s["g_Cursor"] + 6, 35)
        self.assertEqual(self.call(s["GuideUpdateSortInput"]), 1)
        self.assertEqual(m.read32(s["g_MonsterSort"]), 3)

        # Paged monster hit-test clamps at 294 (left col) and 295 (right col) on page 14.
        m.write32(s["g_MonsterPage"], 14)
        m.write16(s["g_Cursor"] + 4, 135)
        m.write16(s["g_Cursor"] + 6, 30 + 9 * 14)
        self.assertEqual(self.call(s["GuideUpdatePagedMonsterInput"]), 1)
        self.assertEqual(m.read32(s["g_MonsterCursor"]), 294)
        m.write16(s["g_Cursor"] + 4, 130 + 185)
        self.assertEqual(self.call(s["GuideUpdatePagedMonsterInput"]), 1)
        self.assertEqual(m.read32(s["g_MonsterCursor"]), 295)

        self.stub_calls("GuideReadWholeFile", "GuideOpenArchive", "GuideSeekFile")
        # Entering the list from the data menu loads a background and starts reading the sound bank.
        self.services[s["GuideStartRead"]] = lambda *a: self.calls.append(("GuideStartRead", a)) or 0
        self.services[s["SsUtReverbOff"]] = lambda *_: 0
        m.write16(s["g_GuideSequence"], 0xFFFF)
        m.write16(s["g_GuideVab"], 0xFFFF)
        self.services[s["rand"]] = lambda *_: 13  # 13 % 9 + '1' = '5'
        m.write32(s["g_PreviousPage"], s["g_DataMenuPage"])
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_GuideAudioState"], 0)
        self.calls.clear()
        page = s["g_MonsterListPage"]
        self.assertEqual(m.read32(page + 28), s["GuidePrepareMonsterPage"])
        self.call(m.read32(page + 28), page, 0xFFFFFFFF)
        self.assertEqual(m.read_bytes(s["g_RandomBgPath"], 15), b"\\BG\\DATF005.LPK")
        self.assertIn("GuideReadWholeFile", [n for n, _ in self.calls])
        self.assertEqual(m.read8(s["g_DeferBodyRead"]), 1)
        self.assertIn("GuideStartRead", [n for n, _ in self.calls])
        self.assertEqual(m.read32(s["g_OnMonsterBankReady"]), s["GuideTransferMonsterBank"])

    def test_monster_page_icons_and_cancel(self):
        s, m = self.sym, self.mem
        self.services[s["GuideCloseIfOpen"]] = lambda *a: self.calls.append(("GuideCloseIfOpen", a)) or 0
        self.services[s["GuidePlayProgram13"]] = lambda *a: self.calls.append(("GuidePlayProgram13", a)) or 0

        m.write32(s["g_MonsterDetailWait"], 1)
        m.write32(s["g_MonsterState"], 0)
        self.assertEqual(self.call(s["GuideCanCancelMonster"]), 0)
        m.write32(s["g_MonsterDetailWait"], 0)
        self.assertEqual(self.call(s["GuideCanCancelMonster"]), 1)
        self.assertEqual([n for n, _ in self.calls], ["GuideCloseIfOpen", "GuidePlayProgram13"])

        item = 0x801F8000
        updated = []
        m.write32(item + 252, 0x80110200)
        self.services[0x80110200] = lambda ptr, arg, *_: updated.append((ptr, arg)) or 0
        m.write32(s["g_MonsterState"], 3)
        m.write16(s["g_MenuSelection"], 2)
        m.write32(s["g_MonsterSort"], 1)

        m.write32(s["g_MonsterPage"], 0)
        self.call(s["GuideUpdatePrevPageIcon"], 0, item)
        self.assertEqual(m.read16(item + 224), 1)
        self.call(s["GuideUpdateNextPageIcon"], 0, item)
        self.assertEqual(m.read16(item + 224), 0)
        self.assertEqual(updated, [(item, 1)])

        updated.clear()
        m.write32(s["g_MonsterPage"], 14)
        self.call(s["GuideUpdatePrevPageIcon"], 0, item)
        self.assertEqual(m.read16(item + 224), 0)
        self.call(s["GuideUpdateNextPageIcon"], 0, item)
        self.assertEqual(m.read16(item + 224), 1)
        self.assertEqual(updated, [(item, 1)])

    def test_sprite_opening_rect_and_color(self):
        s, m = self.sym, self.mem
        slot = s["g_SpriteSlots"] + 132
        target = (-240, 30, 481, 57)
        for flags, rect in ((0, target), (1, (0, 58, 0, 0)), (0x100, (-240, 30, 481, 0)),
                            (0x101, (0, 58, 0, 0))):
            with self.subTest(flags=flags):
                m.write16(slot + 8, flags)
                self.call(s["GuideSetSpriteRect"], 1, 16, 150, 481, 57)
                self.assertEqual(struct.unpack("<4h", m.read_bytes(slot + 16, 8)), rect)
                self.assertEqual(struct.unpack("<4h", m.read_bytes(slot + 84, 8)), target)
                self.assertEqual(struct.unpack("<4h", m.read_bytes(slot + 92, 8)), (-240, 30, 30, 3))

        self.call(s["GuideSetSpriteColor"], 1, 123, 32, 255, 8)
        self.call(s["GuideSetSpriteSecondaryColor"], 1, 9, 8, 7)
        self.call(s["GuideSetSpriteHighlight"], 1, 3, 5, 7)
        self.call(s["GuideSetSpriteSecondaryHighlight"], 1, 4, 6, 8)
        self.assertEqual(m.read_bytes(slot + 44, 16), bytes([9, 123, 32, 255, 1, 9, 8, 7, 1, 3, 5, 7, 1, 4, 6, 8]))
        self.call(s["GuideClearSpriteHighlight"], 1)
        self.call(s["GuideClearSpriteSecondaryHighlight"], 1)
        self.assertEqual(m.read_bytes(slot + 52, 8), bytes([0, 3, 5, 7, 0, 4, 6, 8]))

    def test_sprite_release_and_selection(self):
        s, m = self.sym, self.mem
        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val]) * size) or dst
        first = s["g_SpriteSlots"]
        m.write32(s["g_SpriteCount"], 3)
        m.write_bytes(first, bytes(3 * 132))
        for i in range(3):
            m.write16(first + i * 132 + 8, 0x8000)
        m.write16(first + 4, 1)
        m.write16(first + 6, 0x20)
        self.call(s["GuideShowSprite"], 0)
        self.assertEqual(m.read16(first + 6), 0x22)
        self.call(s["GuideHideSprite"], 0)
        self.assertEqual(m.read16(first + 6), 0x20)
        self.call(s["GuideFreeSprite"], 0)
        self.assertEqual(m.read_bytes(first, 132), bytes(132))
        self.assertEqual(m.read16(first + 132 + 4), 0)
        self.assertEqual(m.read16(first + 264 + 4), 1)
        m.write16(first + 264 + 8, 0x8080)
        self.call(s["GuideFreeAllSprites"])
        self.assertEqual(m.read_bytes(first, 264), bytes(264))
        self.assertEqual(m.read16(first + 264 + 4), 1)
        self.assertEqual(m.read16(first + 264 + 8), 0x80)

    def test_opening_can_be_skipped_after_the_fade(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideFinishWholeFile", "GuideBeginWholeFile", "ClearImage", "DrawSync",
                        "GuidePlayMovie", "GuideOpenArchive", "GuideLoadBank")
        levels = []
        self.services[s["GuideFadePage"]] = lambda level, *_: levels.append(level) or 0
        m.write16(s["g_GuideAudioState"], 0xFFFF)
        m.write16(s["g_Pad1"], 0x20)
        m.write32(s["g_RequestedPage"], 0)
        m.write32(s["g_TitleTicks"], 0)
        for frames in range(1, 66):
            self.call(s["GuideUpdateOpening"], 0)
            if m.read32(s["g_RequestedPage"]):
                break
        # Holding a button skips the still image between the two fades.
        self.assertEqual(levels, list(range(32)) + list(range(30, -1, -1)))
        self.assertEqual(frames, 32 + 32 + 1)
        self.assertEqual(m.read32(s["g_RequestedPage"]), s["g_TitlePage"])
        self.assertEqual(m.read16(s["g_GuideAudioState"]), 0)
        names = [n for n, _ in self.calls if n != "GuidePollCursor"]
        self.assertEqual(names, ["GuideFinishWholeFile", "GuideBeginWholeFile", "ClearImage", "GuideFinishWholeFile",
                                 "DrawSync", "GuidePlayMovie", "ClearImage", "DrawSync", "GuideOpenArchive",
                                 "GuideLoadBank"])

    def test_title_chooses_a_page_and_repeats_the_film(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuidePlayProgram10", "GuidePlayProgram11", "GuideCloseIfOpen",
                        "GuideStopSequence", "GuidePlaySequence", "GuideLoadPage", "ClearImage", "DrawSync")
        films = []
        self.services[s["GuidePlayMovie"]] = lambda film, *_: films.append(
            (m.read32(film + 4), m.read32(film + 8), m.read32(film + 12))) or 0
        m.write8(s["g_FileOpen"], 3)
        m.write32(s["g_CursorTicks"], 0)
        m.write32(s["g_TitleTicks"], 0)
        m.write16(s["g_PageFlags"], 1)
        for button, selection in ((0x1000, 1), (0x4000, 2), (0x4000, 2), (0x1000, 1)):
            m.write16(s["g_Input1"], button)
            self.call(s["GuideUpdateTitle"], 0)
            self.assertEqual(m.read16(s["g_PageFlags"]), selection)
        self.assertEqual(m.read32(s["g_TitleTicks"]), 2)  # only the two frames that changed nothing
        m.write16(s["g_Input1"], 0)
        m.write32(s["g_TitleTicks"], 3600)
        self.call(s["GuideUpdateTitle"], 0)
        self.assertEqual(films, [])
        self.call(s["GuideUpdateTitle"], 0)
        self.assertEqual(films, [(1, 960, 320)])
        # The click of the cursor is shown before the page changes.
        for selection, page in ((1, "g_MainMenuPage"), (2, "g_ControlsPage")):
            m.write16(s["g_PageFlags"], selection)
            m.write32(s["g_RequestedPage"], 0)
            m.write32(s["g_CursorTicks"], 7)
            self.call(s["GuideUpdateTitle"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), 0)
            m.write32(s["g_CursorTicks"], 8)
            self.call(s["GuideUpdateTitle"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), s[page])

    def test_controls_and_film_clips_go_back(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuidePlayProgram11", "SsSeqSetVol", "SsSeqPause", "SsSeqReplay",
                        "ClearImage", "DrawSync")
        m.write16(s["g_PageFlags"], 0)
        m.write32(s["g_TitleTicks"], 0)
        m.write16(s["g_Input1"], 0x20)
        self.call(s["GuideUpdateControls"], 0)
        self.assertEqual(m.read16(s["g_PageFlags"]), 0)  # the first frame ignores the button
        for flags, page in ((1, "g_ControlsPage"), (0, "g_TitlePage")):
            self.call(s["GuideUpdateControls"], 0)
            self.assertEqual((m.read16(s["g_PageFlags"]), m.read32(s["g_RequestedPage"])), (flags, s[page]))
        films = []
        self.services[s["GuidePlayMovie"]] = lambda film, *_: films.append((m.read32(film + 4), m.read32(film + 8))) or 0
        for clip in (0, 10):
            self.calls.clear()
            m.write16(s["g_PageFlags"], clip)
            self.call(s["GuideEnterFilmClip"], 0, 0)
            self.call(s["GuideUpdateFilmClip"], 0)
            self.assertEqual(self.calls, [])
            self.call(s["GuideUpdateFilmClip"], 0)
            self.assertEqual("SsSeqPause" in [n for n, _ in self.calls], clip == 10)
            self.assertEqual(m.read32(s["g_RequestedPage"]), s["g_TownPage"])
        self.assertEqual(films, [(1, 135), (3150, 4215)])

    def test_main_menu_reuses_the_title_read_and_restores_the_selection(self):
        s, m = self.sym, self.mem
        page = s["g_MainMenuPage"]
        prepare = m.read32(page + 28)
        self.assertEqual(prepare, s["GuidePrepareMainMenu"])
        self.assertEqual(m.read32(page + 32), s["GuideEnterMainMenu"])
        self.assertEqual(m.read32(page + 36), s["GuideUpdateMainMenu"])
        self.stub_calls("GuideWaitRead", "GuideOpenArchive", "GuideSeekFile", "GuideReadFileSync",
                        "GuideCloseFile", "GuideReadWholeFile", "GuideBeginBank", "GuideTransferBank")
        # The title already started loading the map menu. Wait for it instead of reading it twice.
        self.services[s["GuidePreviousPage"]] = lambda *_: s["g_TitlePage"]
        m.write8(s["g_FileOpen"], 1)
        m.write16(s["g_GuideAudioState"], 0)
        m.write16(s["g_PageFlags"], 1)
        self.call(prepare, page, 0xFFFFFFFF)
        self.assertEqual([name for name, _ in self.calls], ["GuideWaitRead", "GuideCloseFile", "GuideReadWholeFile"])
        self.assertEqual(m.read16(s["g_PageFlags"]), 0)
        self.assertEqual(m.read8(s["g_FileOpen"]), 3)

        # Returning from the data menu keeps its selection and defers the bank transfer.
        self.calls.clear()
        self.services[s["GuidePreviousPage"]] = lambda *_: s["g_DataMenuPage"]
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_GuideAudioState"], 3)
        m.write16(s["g_PageFlags"], 1)
        self.call(prepare, page, 0xFFFFFFFF)
        self.assertEqual(m.read16(s["g_PageFlags"]), 1)
        self.assertEqual(m.read8(s["g_DeferBodyRead"]), 1)
        self.assertEqual(self.calls[2][1][:2], (0x1C040, s["g_AlternateBody"]))
        self.assertEqual([name for name, _ in self.calls], [
            "GuideOpenArchive", "GuideSeekFile", "GuideReadFileSync", "GuideCloseFile",
            "GuideReadWholeFile", "GuideOpenArchive", "GuideBeginBank"])
        self.call(m.read32(s["g_OnMonsterBankReady"]))
        self.assertEqual((self.calls[-1][0], self.calls[-1][1][0]), ("GuideTransferBank", s["g_MainMenuBank"]))

    def test_main_menu_fades_the_music_and_opens_a_page(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "FntPrint", "GuidePlayProgram10", "GuidePlayProgram11", "GuidePlayProgram13",
                        "GuideCloseIfOpen", "SsSeqStop", "GuideOpenArchive", "GuideSeekFile")
        sizes, volumes = [], []
        self.services[s["GuideReadFile"]] = lambda size, *_: sizes.append(size) or 0
        self.services[s["SsSeqSetVol"]] = lambda seq, left, right, *_: volumes.append((left, right)) or 0
        for name in ("g_MainMenuDelay", "g_MainMenuWait"):
            m.write32(s[name], 0)
        m.write16(s["g_PageFlags"], 0)
        for button, selection in ((0x1000, 0), (0x4000, 1), (0x4000, 2), (0x4000, 2), (0x1000, 1), (0x1000, 0)):
            m.write16(s["g_Input1"], button)
            self.call(s["GuideUpdateMainMenu"], 0)
            self.assertEqual(m.read16(s["g_PageFlags"]), selection)
        for selection, page, callback, size in ((0, "g_WorldMapPage", "GuideUpdateWorldMap", 0xA6BF),
                                                (1, "g_DataMenuPage", "GuideUpdateDataMenu", 0x19BB8),
                                                (2, "g_MakingMenuPage", "GuideUpdateMaking", 0x21A1A)):
            sizes.clear()
            volumes.clear()
            m.write8(s["g_FileOpen"], 0)
            m.write32(s["g_RequestedPage"], 0)
            m.write16(s["g_PageFlags"], selection)
            m.write16(s["g_Input1"], 0x20)
            for _ in range(8):
                self.call(s["GuideUpdateMainMenu"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), 0)
            self.call(s["GuideUpdateMainMenu"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), s[page])
            self.assertEqual(m.read32(s[page] + 36), s[callback])
            self.assertEqual(sizes, [size])
            self.assertEqual(volumes, [(64 - 6 * i, 64 - 6 * i) for i in range(2, 10)])
        m.write16(s["g_Input1"], 0x40)
        self.call(s["GuideUpdateMainMenu"], 0)
        self.assertEqual(m.read32(s["g_RequestedPage"]), s["g_TitlePage"])

    def test_making_menu_routes_to_disc_callbacks(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideUpdateCursor", "GuidePlayProgram11")
        for choice, page, callback in ((0, "g_MakingPicturePage", "GuideUpdateMakingPicture"),
                                       (1, "g_MakingFilmPage", "GuideUpdateFilm")):
            m.write32(s["g_RequestedPage"], 0)
            m.write16(s["g_PageFlags"], choice)
            m.write16(s["g_Input1"], 0x20)
            self.call(s["GuideUpdateMaking"], 0)
            m.write16(s["g_Input1"], 0)
            for _ in range(8):
                self.call(s["GuideUpdateMaking"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), 0)
            self.call(s["GuideUpdateMaking"], 0)
            self.assertEqual(m.read32(s["g_RequestedPage"]), s[page])
            self.assertEqual(m.read32(s[page] + 36), s[callback])

    def test_making_last_picture_loads_on_entry(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideOpenArchive", "GuideSeekFile", "GuideReadArchive",
                        "GuideReadArchiveSync", "GuideCloseFile", "GuideCloseIfOpen", "GuidePlayProgram11",
                        "GuidePlayProgram13")
        m.write8(s["g_FileOpen"], 0)
        m.write32(s["g_MakingPage"], 38)
        m.write16(s["g_Input1"], 0x2000)
        self.call(s["GuideUpdateMakingPicture"], 0)
        self.assertEqual(m.read32(s["g_MakingPage"]), 39)
        self.assertEqual(m.read32(s["g_RequestedPage"]), s["g_MakingPicturePage"])
        self.assertEqual([n for n, _ in self.calls], ["GuidePollCursor", "GuidePlayProgram11"])
        self.calls.clear()
        self.call(s["GuidePrepareMakingPicture"], 0, 0xFFFFFFFF)
        self.assertEqual([n for n, _ in self.calls],
                         ["GuideOpenArchive", "GuideSeekFile", "GuideReadArchiveSync", "GuideCloseFile"])
        self.assertEqual(self.calls[1][1][0], 3409920)
        self.assertEqual(self.calls[2][1][:2], (s["g_AlternateBody"], 98727))
        self.call(s["GuideUpdateMakingPicture"], 0)
        self.assertEqual(m.read32(s["g_BackRequest"]), 1)
        self.assertEqual(m.read32(s["g_MakingPage"]), 39)

    def test_making_movie_volume_and_wait(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideSuspendSource", "GuideStopSequence", "GuidePlaySequence", "GuideResumeSource")
        volumes = []
        self.services[s["GuidePlayMovie"]] = lambda *a: volumes.append((a, m.read32(s["g_MovieVolume"]))) or 0
        self.call(s["GuideEnterFilm"], 0, 0)
        for _ in range(10):
            self.call(s["GuideUpdateFilm"], 0)
        self.assertEqual(volumes, [])
        self.call(s["GuideUpdateFilm"], 0)
        self.assertEqual(volumes, [((s["g_MakingFilm"], 64, 0, 8), 80)])
        self.assertEqual(m.read32(s["g_MovieVolume"]), 127)
        self.assertEqual(m.read32(s["g_BackRequest"]), 1)
        self.assertEqual([n for n, _ in self.calls], [
            "GuideSuspendSource", "GuideStopSequence", "ClearImage", "DrawSync", "ClearImage", "DrawSync",
            "GuidePlaySequence", "GuideResumeSource"])

    def test_gallery_grid_to_archive_index(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideOpenArchive", "GuideSeekFile", "GuideReadArchive")
        # Selection uses eight slots per row, the archive packs five pictures per row.
        for x, y, selection in ((0, 0, 0), (192, 80, 9), (384, 160, 28), (511, 239, 28)):
            m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", x, y))
            self.assertEqual(self.call(s["GuideGallerySelection"]), selection)
        m.write16(s["g_GallerySet"], 0)
        m.write32(s["g_GallerySelection"], 28)
        self.call(s["GuideReadGalleryPicture"])
        self.assertEqual(self.calls[1][1][0], 2392064)
        self.assertEqual(self.calls[2][1][:2], (s["g_BankBody"], 108945))
        self.assertEqual(m.read8(s["g_FileOpen"]), 1)

    def test_world_map_copies_only_active_areas(self):
        s, m = self.sym, self.mem
        world, src, dst = 0x80103000, 0x80104000, 0x80105000
        m.write32(world, src)
        m.write_bytes(src, bytes(range(48)))
        # Count is signed. Both zero and a negative byte leave the destination untouched.
        for count, size in ((0, 0), (0xFF, 0), (2, 32)):
            with self.subTest(count=count):
                m.write8(world + 4, count)
                m.write_bytes(dst, bytes([0xCC]) * 48)
                self.call(s["GuideCopyMapAreas"], world, dst)
                self.assertEqual(m.read_bytes(dst, 48), bytes(range(size)) + bytes([0xCC]) * (48 - size))

    def test_world_map_confirm_waits_for_zoom_and_cancel_wins(self):
        s, m = self.sym, self.mem
        cursor, areas = s["g_MapCursor"], s["g_MapAreas"]
        self.stub_calls("GuidePollCursor", "GuideUpdateWindow", "GuideSetPageLink", "GuideRequestPage",
                        "GuideGoBack", "SsUtKeyOn")
        # Use the first fixed town rectangle from the disc. Its bottom right corner is inside.
        world = s["g_WorldMap"]
        size = m.read8(world + 4) * 16
        m.write32(areas + size, 0x12345678)
        self.call(s["GuideCopyMapAreas"], world, areas)
        self.assertEqual(m.read_bytes(areas, size), m.read_bytes(m.read32(world), size))
        self.assertEqual(m.read32(areas + size), 0x12345678)
        m.write_bytes(cursor + 4, m.read_bytes(areas + 20, 4))
        m.write32(s["g_MapNameArea"], 1)
        m.write32(s["g_MapNameOpen"], 1)
        m.write16(s["g_Input1"], 0x20)
        self.call(s["GuideUpdateWorldMap"], 0)
        self.assertEqual(m.read16(s["g_PageFlags"]), 1)
        self.assertEqual(m.read32(s["g_MapWait"]), 1)
        self.assertEqual(m.read32(s["g_MapTown"]), m.read16(areas + 26))
        m.write16(s["g_Input1"], 0)
        self.calls.clear()
        for _ in range(7):
            self.call(s["GuideUpdateWorldMap"], 0)
        self.assertEqual(self.calls, [])
        self.call(s["GuideUpdateWorldMap"], 0)
        self.assertEqual([(n, args[0]) for n, args in self.calls],
                         [("GuideSetPageLink", s["g_MapZoomLink"]), ("GuideRequestPage", s["g_TownPage"])])
        self.assertEqual(m.read32(s["g_SelectedTown"]), m.read16(areas + 26))
        self.assertEqual(m.read_bytes(s["g_ZoomRect"], 8), struct.pack("<4h", 0, 0, 512, 240))
        self.assertEqual((m.read16(s["g_ZoomX"]), m.read16(s["g_ZoomY"])),
                         struct.unpack("<2H", m.read_bytes(s["g_MapPoints"] + 4, 4)))
        # Cross and Circle together take the back path, even over an open town.
        m.write16(s["g_Input1"], 0x60)
        self.calls.clear()
        for _ in range(9):
            self.call(s["GuideUpdateWorldMap"], 0)
        self.assertEqual([n for n, _ in self.calls], ["GuidePollCursor", "GuideGoBack"])
        self.assertEqual(m.read32(s["g_MapBack"]), 0)

    def test_world_map_airship_returns_at_another_height(self):
        s, m = self.sym, self.mem
        ship, area, point = s["g_Airship"], s["g_MapAreas"], s["g_MapPoints"]
        m.write_bytes(ship, struct.pack("<5h", -30, 200, 40, 20, 8))
        self.call(s["GuideMoveAirship"])
        self.assertEqual(struct.unpack("<5h", m.read_bytes(ship, 10)), (-38, 200, 40, 20, 8))
        self.assertEqual(struct.unpack("<4h", m.read_bytes(area, 8)), (-38, 200, 2, 220))
        self.assertEqual(struct.unpack("<2h", m.read_bytes(point, 4)), (-18, 210))
        # It leaves on the left, slows down and climbs from the lower half.
        self.call(s["GuideMoveAirship"])
        self.assertEqual(struct.unpack("<5h", m.read_bytes(ship, 10)), (512, 98, 40, 20, 6))
        # A slow airship speeds up and descends from the upper half.
        m.write_bytes(ship, struct.pack("<5h", -40, 10, 40, 20, 3))
        self.call(s["GuideMoveAirship"])
        self.assertEqual(struct.unpack("<5h", m.read_bytes(ship, 10)), (512, 184, 40, 20, 6))

    def test_world_map_background(self):
        s, m = self.sym, self.mem
        grid, bg = s["g_MapGrid"], s["g_MapBackground"]
        cells, index = 0x8016FC00, 0x8016E400
        archive = list(members(self.resources["NPK_WM.NPK"]))
        for member, addr in ((3, cells), (4, index)):
            data = bytearray()
            expand(archive[member], data)
            m.write_bytes(addr - 8, data)

        def check(columns, rows, width, height):
            m.write_bytes(grid, b"\xff" * 16)
            m.write_bytes(bg, b"\xff" * 36)
            self.call(s["GuideInitMapBackground"])
            self.assertEqual(struct.unpack("<2B2H2x2I", m.read_bytes(grid, 16)),
                             (width, height, columns, rows, cells, index))
            self.assertEqual(struct.unpack("<I6h3BxI4hi", m.read_bytes(bg, 36)),
                             (0x08000000, 0, 0, 512, 240, 0, 0, 128, 128, 128, grid, 256, 120, 4096, 4096, 0))

        check(8, 4, 64, 64)
        # Different dimensions distinguish the two axes and check unsigned widening.
        m.write_bytes(index - 4, bytes((0x81, 0xFE, 32, 16)))
        check(0x81, 0xFE, 32, 16)

    def test_map_picture_zooms_and_shrinks(self):
        s, m = self.sym, self.mem
        entry, anim, data = 0x80103000, 0x80104000, 0x80105000
        m.write_bytes(data, struct.pack("<IHHHBBhh", 0, 1, 1, 0, 1, 0, 0, 0))
        m.write32(data + 16, 1)
        self.call(s["GuideInitAnim"], anim, data)
        sprite = data + 20
        m.write32(sprite + 8, 0x08000000)
        m.write_bytes(sprite + 16, struct.pack("<2h", 64, 32))
        m.write_bytes(entry, bytes(32))
        m.write_bytes(entry + 14, struct.pack("<2h", 100, 60))
        selection = m.read16(entry + 2)
        m.write16(s["g_PageFlags"], selection)

        def state():
            return struct.unpack("<2h", m.read_bytes(anim + 218, 4)) + (m.read16(sprite + 36),)

        self.call(s["GuideZoomPictureEntry"], entry, anim)
        self.assertEqual(state(), (68, 44, 1))
        self.assertEqual(struct.unpack("<2h", m.read_bytes(sprite + 32, 4)), (32, 16))
        self.assertEqual(m.read32(sprite + 8), 0)
        m.write16(anim + 230, 8)
        self.call(s["GuideZoomPictureEntry"], entry, anim)
        self.assertEqual(state(), (146, 74, 2048))
        m.write16(anim + 230, 17)
        self.call(s["GuideZoomPictureEntry"], entry, anim)
        self.assertEqual(state()[:2], (224, 104))
        # Page flag 100 plays the zoom backwards.
        m.write16(s["g_PageFlags"], 100)
        m.write16(anim + 230, 5)
        self.call(s["GuideZoomPictureEntry"], entry, anim)
        self.assertEqual(state(), (107, 59, 1024))
        self.assertEqual(m.read16(anim + 230), 4)

    def test_town_archive_offsets_and_thumbnails(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideOpenArchive", "GuideSeekFile", "GuideBeginPackedRead", "GuideSetTriggerMask",
                        "GuideWaitRead", "GuideEndPackedRead", "OpenTIM", "ReadTIM", "LoadImage", "GuideReadFileSync",
                        "GuideReadFile", "GuideCloseFile")
        areas = 0x80104000
        entry = struct.pack("<IbB2x7I", areas, 2, 0x23, 0x10000, 0x280, 0, 0x300, 0x40, 0x500, 0x80)
        table = s["g_TownTable"] + 2 * len(entry)
        m.write_bytes(table, entry)
        m.write32(s["g_SelectedTown"], 2)
        m.write8(s["g_FileOpen"], 0)
        m.write_bytes(areas, struct.pack("<6hI", 10, 20, 50, 80, 0x30, 2, 0))
        m.write_bytes(areas + 16, struct.pack("<6hI", 60, 90, 80, 100, 0x40, 1, 0))
        self.call(s["GuidePrepareTown"], s["g_TownPage"], 0xFFFFFFFF)
        self.assertEqual([a[0] for name, a in self.calls if name == "GuideSeekFile"], [0x10280, 0x10300, 0x10500])
        self.assertEqual(m.read_bytes(s["g_TownMap"], len(entry)), entry)
        self.assertEqual(m.read8(table + 5), 3)  # Only the table loses the return marker.
        self.assertEqual(m.read_bytes(s["g_MapAreas"], 32), m.read_bytes(areas, 32))
        self.assertEqual(m.read32(s["g_TownEntryCount"]), 14)
        item = s["g_TownEntries"] + 13 * 48
        self.assertEqual(m.read_bytes(item, 4), struct.pack("<2h", 2, 3))
        self.assertEqual(m.read_bytes(item + 14, 4), struct.pack("<2h", 30, 50))
        # The image index is written, then the image count is reset.
        self.assertEqual(m.read16(s["g_TownImages"] + 3 * 20), 2)
        self.assertEqual(m.read32(s["g_TownImageCount"]), 3)

    def test_town_return_marker_and_wipe_sounds(self):
        s, m = self.sym, self.mem
        self.stub_calls("GetDispEnv", "GuideInitSprites", "GuideCreateSprite", "GuideSetSpriteColor",
                        "GuideSetSpriteSecondaryColor", "GuideHideSprite", "GuideCloseIfOpen")
        self.services[s["memset"]] = lambda dst, val, n, *_: m.write_bytes(dst, bytes([val]) * n) or dst
        m.write8(s["g_TownMap"] + 4, 3)
        m.write8(s["g_TownMap"] + 5, 0x13)
        m.write32(s["g_TownArea"], 0)
        m.write32(s["g_PreviousTown"], 7)
        m.write32(s["g_SelectedTown"], 9)
        m.write32(s["g_TownExit"], 0x13)
        # Skip one matching exit. The middle area leads to the same town by a different kind of exit.
        for i, kind in enumerate((0x13, 0x15, 0x13)):
            x = 50 + 80 * i
            m.write_bytes(s["g_MapAreas"] + i * 16, struct.pack("<6hI", x, 40, x + 20, 50, kind, 7, 0))
        self.call(s["GuideEnterTown"], 0, 0xFFFFFFFF)
        self.assertEqual(m.read_bytes(s["g_TownCursor"] + 4, 4), struct.pack("<2h", 220, 45))
        self.assertEqual(m.read32(s["g_PreviousTown"]), 9)
        self.assertEqual(m.read32(s["g_TownExit"]), 0)

        wipes = (("g_BlendWipe", "GuidePlayMapBlend"), ("g_FadeWipe", "GuidePlayMapFade"))
        for wipe, _ in wipes:
            m.write32(s[wipe] + 16, 0)
        saved = {wipe: m.read_bytes(s[wipe], 24) for wipe, _ in wipes}
        self.call(s["GuideEnterTown"], 0, 0)
        for wipe, sound in wipes:
            expected = saved[wipe][:16] + struct.pack("<I", s[sound]) + saved[wipe][20:]
            self.assertEqual(m.read_bytes(s[wipe], 24), expected)

    def test_town_monster_areas_and_leaving(self):
        s, m = self.sym, self.mem
        self.stub_calls("strcpy", "GuidePollCursor", "GuideShowTownName", "GuideCloseIfOpen", "GuideMonsterFile",
                        "GuideOpenArchive", "GuideSeekFile", "GuideReadArchive", "GuideUpdateWindow",
                        "GuidePlayMapAccept", "GuideHideTownName", "GuideRequestPage", "GuideSetPageLink")
        name = 0x80106000
        m.write_bytes(name, b"NAME\0")
        m.write8(s["g_TownMap"] + 4, 2)
        areas = s["g_MapAreas"]
        m.write_bytes(areas, struct.pack("<6hI", 10, 10, 50, 50, 0x40, 7, name))
        m.write_bytes(s["g_TownCursor"] + 4, struct.pack("<2h", 120, 120))
        # Kinds of enemies follow each other in the archive, summons and heroes have archives of their own.
        for kind, number, group, index in ((0x70, 5, 3, 5), (0x71, 5, 3, 27), (0x72, 5, 3, 40), (0x73, 5, 3, 54),
                                           (0x174, 5, 3, 70), (0x62, 4, 2, 4)):
            m.write_bytes(areas + 16, struct.pack("<6hI", 100, 100, 150, 150, kind, number, name))
            m.write16(s["g_PageFlags"], 100)
            m.write16(s["g_Input1"], 0)
            m.write8(s["g_MapDelay"], 0)
            m.write8(s["g_FileOpen"], 0)
            m.write32(s["g_TownNameOpen"], 0)
            m.write32(s["g_TownWait"], 0)
            self.call(s["GuideUpdateTown"], 0)
            self.assertEqual(m.read32(s["g_MapSelected"]), 1)
            self.assertEqual((m.read32(s["g_MonsterClass"]), m.read32(s["g_MonsterIndex"])), (group, index))
            self.assertEqual(m.read8(s["g_FileOpen"]), 1)
        # A press waits eight frames, then remembers the area and the town for the way back.
        m.write32(s["g_TownNameOpen"], 1)
        m.write32(s["g_TownNameArea"], 1)
        m.write16(s["g_Input1"], 0x20)
        for _ in range(9):
            self.call(s["GuideUpdateTown"], 0)
            m.write16(s["g_Input1"], 0)
        self.assertEqual(m.read32(s["g_TownWait"]), 0)
        self.assertEqual([m.read32(s[n]) for n in ("g_SelectedTown", "g_PreviousTown", "g_TownExit", "g_TownArea")],
                         [7, 4, 0x62, 1])

    def test_data_menu_opens_ride_list_and_page(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideSpriteState", "GuideSpriteRollingUp", "GuidePlayProgram10",
                        "GuidePlayProgram11", "GuideCreateSprite", "GuideSetSpriteRect", "GuideSetSpriteColor",
                        "GuideOpenWindow", "GuideUpdateWindow", "GuideUpdateCursor", "GuideSetMonsterHighlight",
                        "GuideRequestPage", "memset")
        self.services[s["GuideWindowResult"]] = lambda *_: 6
        entry, anim = 0x80103000, 0x80104000
        self.services[0x80103800] = lambda _, frame, *__: self.calls.append(("frame", frame)) or 0
        m.write32(anim + 256, 0x80103800)
        m.write32(s["g_DataState"], 0)
        m.write32(s["g_DataDelay"], 0)
        m.write32(s["g_DataWait"], 0)
        # The selection moves between the four kinds and stops at both ends.
        m.write32(s["g_MonsterMode"], 0)
        for buttons, mode in ((0x1000, 0), (0x4000, 1), (0x4000, 2), (0x4000, 3), (0x4000, 3), (0x1000, 2)):
            m.write16(s["g_Input1"], buttons)
            self.call(s["GuideUpdateDataCursorEntry"], entry, anim)
            self.assertEqual(m.read32(s["g_MonsterMode"]), mode)
            self.assertEqual(self.calls[-1], ("frame", mode))
        # Vehicles open a second list, whose choice leads to their page.
        for _ in range(2):
            m.write16(s["g_Input1"], 0x20)
            self.call(s["GuideUpdateDataMenu"], 0)
            self.assertEqual(m.read32(s["g_DataState"]), 99)
            m.write16(s["g_Input1"], 0)
            for _ in range(9):
                self.call(s["GuideUpdateDataMenu"], 0)
            self.assertEqual(m.read32(s["g_DataState"]), 1)
        self.assertEqual(m.read16(s["g_Ride"]), 6)
        self.assertEqual([a[0] for n, a in self.calls if n == "GuideRequestPage"], [s["g_RidePage"]])

    def test_item_lists_move_turn_pages_and_print_numbers(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePlayProgram10", "GuideCloseIfOpen", "GuideUpdateWindow", "GuideSetCursorPos",
                        "GuideReadItemPicture")
        self.services[s["GuideInputType"]] = lambda *_: 1
        for page, kind, text in ((0, 1, b"01/02"), (6, 2, b"07/07"), (11, 3, b"12/04")):
            self.call(s["GuideFormatItemPageNumber"], page, kind)
            self.assertEqual(m.read_bytes(s["g_MonsterPageNumber"], 6), text + b"\0")
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 0, 0))
        m.write16(s["g_Input1"], 0)
        # Aerith has eleven weapons. Down from the last occupied right-hand slot stays there.
        selection, count = s["g_WeaponSelection"], s["g_WeaponCount"]
        m.write32(s["g_WeaponHero"], 4)
        m.write32(selection + 16, 6)
        self.assertEqual(m.read32(count + 16), 11)
        for button, expected in ((0x2000, 7), (0x2000, 7), (0x4000, 9), (0x4000, 9), (0x8000, 8), (0x4000, 10),
                                 (0x2000, 10), (0x1000, 8)):
            m.write32(s["g_MonsterInput"], button)
            self.call(s["GuideUpdateWeapons"])
            self.assertEqual(m.read32(selection + 16), expected)
        # The shoulder buttons turn the pages of twenty items and stop at both ends.
        kind = 1
        m.write16(s["g_ItemKind"], kind)
        item, state = s["g_ItemSelection"] + 4 * kind, s["g_MonsterPageState"]
        m.write32(item, 5)
        self.assertEqual(m.read32(s["g_ItemCount"] + 4 * kind), 32)
        for button, expected, turned in ((8, 25, 255), (8, 25, 1), (4, 5, 255), (4, 5, 1)):
            m.write32(state, 1)
            m.write32(s["g_MonsterInput"], button)
            m.write16(s["g_Input1"], 0)
            self.call(s["GuideUpdateItems"])
            self.assertEqual((m.read32(item), m.read32(state)), (expected, turned))
        # The pointer chooses a name from the second column.
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 300, 90))
        m.write16(s["g_Input1"], 0x20)
        self.assertEqual(self.call(s["GuideUpdateItemInput"]), 0)
        self.assertEqual(m.read32(item), 9)

    def test_materia_pointer_and_simultaneous_confirm_cancel(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePlayProgram10", "GuideCloseIfOpen", "GuideUpdateWindow", "GuideReadItemPicture")
        self.services[s["GuideInputType"]] = lambda *_: 1
        m.write32(s["g_MonsterInput"], 0)
        m.write32(s["g_MateriaColor"], 0)
        m.write16(s["g_Input1"], 0x60)
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 140, 44))

        def transition():
            return m.read32(s["g_MonsterPageState"]), m.read32(s["g_MonsterNextState"])

        # On the colour list, clicking Support takes priority over cancelling.
        self.call(s["GuideUpdateMateriaColor"])
        self.assertEqual(m.read32(s["g_MateriaColor"]), 1)
        self.assertEqual(transition(), (99, 2))
        # The right column of the last row is empty. The pointer selects the last
        # entry instead, but on this screen cancel takes priority over the click.
        self.assertEqual(m.read32(s["g_MateriaCount"] + 4), 13)
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 300, 114))
        self.call(s["GuideUpdateMateria"])
        self.assertEqual(m.read32(s["g_MateriaSelection"] + 4), 12)
        self.assertEqual(transition(), (127, 2))
        self.assertEqual(m.read16(s["g_Input1"]), 0x8E0)

    def test_item_pictures_come_from_their_archives_and_turn(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideCloseIfOpen", "GuidePlayProgram13", "GuideRequestPage", "GuideSetPageLink",
                        "GuideSetTriggerMask", "GuideSeekFile", "GuideReadArchive")
        names = []
        self.services[s["GuideOpenArchive"]] = lambda name, *_: names.append(m.read_bytes(name, 21).split(b"\0")[0]) or 0
        self.services[s["GuideInputType"]] = lambda *_: 0
        # Each kind has its archive. A picture is its group of five plus its place there.
        for kind, group, picture, archive in ((0, "g_WeaponGroups", "g_WeaponPictures", b"NPK_WEP.NPK"),
                                              (1, "g_ArmorGroups", "g_ArmorPictures", b"NPK_BOU.NPK"),
                                              (2, "g_AccessoryGroups", "g_AccessoryPictures", b"NPK_ACC.NPK"),
                                              (3, None, "g_MateriaPictures", b"ITEM\\MATER\\MATER.FFD"),
                                              (4, "g_OtherItemGroups", "g_OtherItemPictures", b"NPK_ETC.NPK")):
            m.write16(s["g_ItemKind"], kind)
            m.write32(s["g_ItemSelection"] + 4 * kind, 7)
            m.write32(s["g_WeaponHero"], 1)
            m.write32(s["g_WeaponSelection"] + 4, 3)
            m.write32(s["g_MateriaColor"], 1)
            m.write32(s["g_MateriaSelection"] + 4, 3)
            index = {0: 19, 3: 25}.get(kind, 7)  # weapons and materia follow those of the lists before theirs
            offset = m.read32(s[picture] + 8 * index) + (m.read32(s[group] + 8 * (index // 5)) if group else 0)
            size = m.read32(s[picture] + 8 * index + 4)
            self.calls.clear()
            self.call(s["GuideReadItemPicture"], s["g_PreviewBuf"])
            self.assertEqual(names.pop(), archive)
            self.assertEqual([(n, a[0]) for n, a in self.calls], [("GuideSeekFile", offset),
                                                                 ("GuideReadArchive", s["g_PreviewBuf"])])
            self.assertEqual(self.calls[1][1][1], size)
            # An item of a town has the same picture.
            m.write32(s["g_MonsterClass"], kind)
            m.write32(s["g_MonsterIndex"], index)
            self.call(s["GuideMonsterFile"], 0x80100000, 0x80100040, 0x80100044)
            self.assertEqual(m.read_bytes(0x80100000, len(archive) + 1), archive + b"\0")
            self.assertEqual((m.read32(0x80100040), m.read32(0x80100044)), (offset, size))
        # Turning waits eight frames, then opens the same page again with the link of the direction.
        m.write16(s["g_ItemKind"], 1)
        m.write32(s["g_ItemSelection"] + 4, 30)
        m.write8(s["g_FileOpen"], 3)
        for name in ("g_PictureDelay", "g_PictureState", "g_MonsterWait"):
            m.write32(s[name], 0)
        for button, selection, link in ((0x2000, 31, 1), (0x2000, 31, None), (0x8000, 30, 0)):
            self.calls.clear()
            m.write16(s["g_Input1"], button)
            self.call(s["GuideUpdateItemPicture"], 0)
            self.assertEqual(m.read32(s["g_ItemSelection"] + 4), selection)
            self.assertEqual(m.read32(s["g_PictureState"]), 0 if link is None else 99)
            m.write16(s["g_Input1"], 0)
            for _ in range(9):
                self.call(s["GuideUpdateItemPicture"], 0)
            links = [a[0] for n, a in self.calls if n == "GuideSetPageLink"]
            self.assertEqual(links, [] if link is None else [s["g_ItemPictureLinks"] + 28 * link])

    def test_item_page_clears_only_the_three_list_flags(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideSetCursorBounds", "GuideOpenWindow", "GuideResetWindow", "GuideCreateSprite",
                        "GuideSetSpriteRect", "GuideSetSpriteColor", "GuideUpdateWindow")
        self.services[s["GuidePreviousPage"]] = lambda *_: s["g_DataMenuPage"]
        self.services[s["memset"]] = lambda dst, val, n, *_: m.write_bytes(dst, bytes([val]) * n) or dst
        m.write16(s["g_GuideAudioState"], 3)
        m.write32(s["g_MenuHighlight"], 1)
        base = s["g_Highlights"]
        borders = [bytes([i + 1]) * 16 for i in range(3)]
        for i, border in enumerate(borders):
            m.write_bytes(base + i * 20, struct.pack("<I", 1) + border)
        self.call(s["GuideEnterItemPage"], 0, 0xFFFFFFFF)
        self.assertEqual(m.read_bytes(base, 60), b"".join(bytes(4) + border for border in borders))
        self.assertEqual(m.read32(s["g_MenuHighlight"]), 1)

    def test_town_item_prefetch_and_return_delay(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideSetTriggerMask", "GuideCloseIfOpen", "GuideOpenArchive", "GuideSeekFile",
                        "GuideBeginPackedRead", "GuidePollCursor", "GuideRequestPage", "GuideSetPageLink")
        m.write32(s["g_SelectedTown"], 2)
        m.write_bytes(s["g_TownTable"] + 2 * 36 + 8, struct.pack("<2I", 0x10000, 0x280))
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_Input1"], 0x40)
        self.call(s["GuideEnterTownItem"], 0, 0xFFFFFFFF)
        self.calls.clear()
        # The town starts loading on the first frame, even though cancel is ignored for four frames.
        for delay in (3, 2, 1, 0):
            self.call(s["GuideUpdateTownItem"], 0)
            self.assertEqual(m.read32(s["g_PictureDelay"]), delay)
        self.assertEqual([name for name, _ in self.calls],
                         ["GuideCloseIfOpen", "GuideOpenArchive", "GuideSeekFile", "GuideBeginPackedRead"])
        self.assertEqual([args[0] for _, args in self.calls[1:]], [s["g_TownArchive"], 0x10280, s["g_AlternateBody"]])
        self.assertEqual(m.read_bytes(s["g_TownArchive"], 18), b"TOWN\\FF_TTOWN.NPK\0")
        self.assertEqual(m.read8(s["g_FileOpen"]), 1)
        self.calls.clear()
        self.call(s["GuideUpdateTownItem"], 0)
        self.assertEqual([(name, args[0]) for name, args in self.calls],
                         [("GuidePollCursor", s["g_Cursor"]), ("GuideRequestPage", s["g_TownPage"]),
                          ("GuideSetPageLink", s["g_TownLink"])])

    def test_item_page_opens_the_hero_list_and_goes_back(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideUpdateWindow", "GuideOpenWindow", "GuideCloseWindow", "GuideResetWindow",
                        "GuideFreeSprite", "GuideShowSprite", "GuideCreateSprite", "GuideSetSpriteRect", "memset",
                        "GuideSetSpriteColor", "GuideSetCursorPos", "GuidePlayProgram10", "GuidePlayProgram11",
                        "GuidePlayProgram13", "GuideCloseIfOpen", "GuideUpdateCursor", "GuideDrawHelpShade",
                        "GuideReadItemPicture", "GuideFreeAllSprites")
        self.services[s["GuideWindowResult"]] = lambda *_: 0
        self.services[s["GuideInputType"]] = lambda *_: 1
        for name in ("g_MonsterPageState", "g_MonsterWait", "g_MonsterDelay", "g_WeaponHero"):
            m.write32(s[name], 0)
        m.write16(s["g_ItemKind"], 0)
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 0, 0))

        def press(buttons):
            m.write16(s["g_Input1"], buttons)
            self.call(s["GuideUpdateItemPage"], 0)
            m.write16(s["g_Input1"], 0)
            for _ in range(9):
                self.call(s["GuideUpdateItemPage"], 0)
            return m.read32(s["g_MonsterPageState"])

        self.assertEqual(press(0x20), 1)
        self.assertEqual(m.read32(s["g_WindowTextPtr"]), s["g_HeroText"])
        self.assertEqual(press(0x20), 2)
        self.assertEqual(m.read32(s["g_WindowTextPtr"]), s["g_CloudWeapons"])
        self.assertEqual(press(0x40), 1)
        self.assertEqual(m.read32(s["g_WindowTextPtr"]), s["g_HeroText"])
        self.assertEqual(self.call(s["GuideLeaveItemPage"], 0, 0), 0)
        self.assertEqual(press(0x40), 0)
        self.assertEqual(self.call(s["GuideLeaveItemPage"], 0, 0), 1)

    def test_town_lift_copies_choices_and_loads_the_selected_floor(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideCloseIfOpen", "GuidePlayMapFade", "GuideRequestPage", "GuideSetPageLink",
                        "GuideOpenArchive", "GuideSeekFile", "GuideBeginPackedRead", "GuidePlayProgram11",
                        "GuideUpdateWindow")
        self.services[s["GuideInputType"]] = lambda *_: 0
        # A marker of kind 0x51 refers to the list in the following area.
        areas, choices = s["g_MapAreas"], 0x80106000
        floors = struct.pack("<ihhihh", 6, 9, 0, 6, 11, 1)
        m.write_bytes(choices, floors)
        m.write_bytes(areas, struct.pack("<6hI", 0, 0, 0, 0, 0x40, 7, 0))
        m.write_bytes(areas + 16, struct.pack("<6hI", 0, 0, 0, 0, 0x51, 0, 0))
        m.write_bytes(areas + 32, struct.pack("<6hI", 0, 0, 0, 0, 0x50, 2, choices))
        m.write8(s["g_TownMap"] + 4, 3)
        m.write32(s["g_MapSelected"], 1)
        m.write16(s["g_PageFlags"], 100)
        m.write32(s["g_TownWait"], 8)
        self.call(s["GuideUpdateTown"], s["g_TownPage"])
        self.assertEqual((self.calls[-1][0], self.calls[-1][1][0]), ("GuideRequestPage", s["g_FloorPage"]))
        self.assertEqual(m.read32(s["g_TownChoiceCount"]), 2)
        self.assertEqual(m.read_bytes(s["g_TownChoices"], 16), floors)
        page = s["g_FloorPage"]
        self.call(m.read32(page + 28), page, 0xFFFFFFFF)
        self.assertEqual(m.read32(s["g_TownIndex"]), 7)
        update = m.read32(page + 36)
        self.assertEqual(update, s["GuideUpdateFloors"])
        m.write_bytes(s["g_TownTable"] + 11 * 36 + 8, struct.pack("<2I", 0x4000, 0x520))
        m.write32(s["g_MonsterPageState"], 0)
        m.write32(s["g_MonsterWait"], 0)
        m.write32(s["g_TownChoiceCursor"], 1)
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_Input1"], 0x20)
        self.call(update, page)
        self.assertEqual(m.read32(s["g_SelectedTown"]), 11)
        self.assertEqual(m.read32(s["g_MonsterPageState"]), 199)
        self.calls.clear()
        m.write16(s["g_Input1"], 0)
        for _ in range(8):
            self.call(update, page)
        self.assertEqual(self.calls, [])
        self.call(update, page)
        self.assertEqual([(n, a[0]) for n, a in self.calls[:-1]],
                         [("GuideOpenArchive", s["g_TownArchive"]), ("GuideSeekFile", 0x4520),
                          ("GuideBeginPackedRead", s["g_AlternateBody"]), ("GuideRequestPage", s["g_TownPage"]),
                          ("GuideSetPageLink", s["g_TownLink"])])
        self.assertEqual(self.calls[-1][0], "GuidePlayProgram11")

    def test_floor_and_shop_map_icons(self):
        s, m = self.sym, self.mem
        anim, advance = 0x80104000, 0x80105000
        m.write32(anim + 252, advance)
        self.services[advance] = lambda ptr, mode, *_: self.calls.append((ptr, mode)) or 0
        m.write32(s["g_SelectedTown"], 3)
        marks = s["g_TownTable"] + 3 * 36 + 5
        for page, prepare, update, visible in (("g_FloorPage", "GuidePrepareFloors", "GuideUpdateFloors", True),
                                               ("g_ShopPage", "GuidePrepareShop", "GuideUpdateShop", False)):
            self.assertEqual(m.read32(s[page] + 28), s[prepare])
            self.assertEqual(m.read32(s[page] + 36), s[update])
            self.call(s[prepare], s[page], 0xFFFFFFFF)
            # Only the arrow also needs bit 1 in the town's marks.
            for icon, bits, show in (("GuideUpdateTownArrow", 1, False), ("GuideUpdateTownArrow", 2, visible),
                                     ("GuideUpdateTownMark", 0, visible)):
                self.calls.clear()
                m.write8(marks, bits)
                m.write16(anim + 224, 0)
                self.call(s[icon], 0, anim)
                self.assertEqual((m.read16(anim + 224), m.read16(anim + 228)), (0, 128) if show else (1, 0))
                self.assertEqual(self.calls, [(anim, 1)] if show else [])

    def test_monster_text_wraps_lists_and_names_missing_values(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideOpenWindow", "GuideResetWindow", "GuideCloseWindow")
        numbers = []
        self.services[s["GuideFormatPageNumber"]] = lambda page, kind, *_: numbers.append((page, kind)) or 0

        def text(address):
            data = m.read_bytes(address, 1024)
            return data[:data.index(0)]

        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val]) * size) or dst
        self.services[s["strcat"]] = lambda dst, src, *_: m.write_bytes(dst + len(text(dst)), text(src) + b"\0") or dst
        self.services[s["strlen"]] = lambda src, *_: len(text(src))
        data, areas, number = 0x80130000, 0x80150000, 3
        monster = data + 724 * number
        m.write_bytes(monster, bytes(724))
        m.write32(s["g_Monsters"], data)
        m.write32(s["g_AreaNames"], areas)
        m.write32(s["g_MonsterCursor"], 1)
        m.write16(s["g_MonsterList"] + 2, number)

        def page(index):
            self.call(s["GuideFormatMonsterDetail"], index)
            return text(s["g_MonsterTextBuf"]).decode("cp932")

        for offset, value in ((0, b"NAME"), (32, b"12"), (36, b"300"), (46, b"40"), (52, b"55"), (60, b"6"), (66, b"70")):
            m.write_bytes(monster + offset, value + b"\0")
        m.write_bytes(areas + 32 * 2, b"AREA2\0")
        m.write_bytes(areas + 32 * 5, b"AREA5\0")
        m.write_bytes(monster + 660, struct.pack("<3i", 2, 5, 2))
        self.assertEqual(page(0), "名前　~f\x04NAME~f\x0f　\nレベル　12　経験値　55　\nＨＰ　300　ＡＰ　6　ＭＰ　40　ギル　70　\n"
                                  "出現地域　AREA5/AREA2")
        self.assertEqual([page(i) for i in (2, 3, 4)], ["属性　なし", "無効ステータス　なし", "あやつり　なし"])
        for offset, value in ((72, b"T"), (136, b"S"), (200, b"M")):
            m.write_bytes(monster + offset, value + b"\0")
        self.assertEqual(page(1), "お宝　T　\n盗む　S　\n変化　M")
        # The threshold counts encoded bytes, excluding the label and indentation.
        for offset, index, head, indent in ((232, 2, "属性　", 3), (360, 3, "無効ステータス　", 8)):
            m.write_bytes(monster + offset, b"a" * 37 + b"/b\0")
            self.assertEqual(page(index), head + "a" * 37 + "\n" + "　" * indent + "b")
            m.write_bytes(monster + offset, b"a" * 36 + b"/b\0")
            self.assertEqual(page(index), head + "a" * 36 + "/b")
            full = "火" * 18 + "a"
            m.write_bytes(monster + offset, (full + "/b\0").encode("cp932"))
            self.assertEqual(page(index), head + full + "\n" + "　" * indent + "b")
        for first, between in ((14, "/"), (15, "　\n　　　　　")):
            m.write_bytes(monster + 540, b"x" * first + b"\0")
            m.write_bytes(monster + 580, b"y" * 16 + b"\0")
            m.write_bytes(monster + 620, b"z\0")
            self.assertEqual(page(4), "あやつり　" + "x" * first + "/" + "y" * 16 + between + "z")
        self.assertEqual({kind for _, kind in numbers}, {1})

        # Read the final record through the sorted list, exercising the stride in MLIST.LPK.
        records, _, _ = monster_tables(self.resources["TEXT/MLIST.LPK"])
        m.write_bytes(data, records)
        m.write16(s["g_MonsterList"] + 2, 295)
        self.assertEqual(page(1), "お宝　手榴弾　\n盗む　鎮静剤　\n変化　手榴弾")
        self.assertEqual(page(4), "あやつり　マシンガン/手榴弾")

    def test_bestiary_routes_to_the_three_detail_pages(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePlayProgram11", "GuideSetMonsterHighlight", "GuideDrawHelpShade",
                        "GuideInputType", "GuidePollCursor")
        page = s["g_MonsterListPage"]
        self.assertEqual(m.read32(page + 32), s["GuideEnterMonsterPage"])
        self.assertEqual(m.read32(page + 36), s["GuideUpdateMonsterLists"])
        m.write16(s["g_Input1"], 0)
        for choice, state, detail in ((0, 100, "Hero"), (1, 100, "Summon"), (2, 103, "Monster")):
            m.write16(s["g_MenuSelection"], choice)
            m.write32(s["g_MonsterState"], state)
            m.write32(s["g_MonsterSubstate"], 3)
            m.write32(s["g_MonsterDetailWait"], 8)
            m.write32(s["g_RequestedPage"], 0)
            self.call(m.read32(page + 36), page)
            target = m.read32(s["g_RequestedPage"])
            self.assertEqual(target, s[f"g_{detail}DetailPage"])
            self.assertEqual(m.read32(target + 36), s[f"GuideUpdate{detail}Detail"])

    def test_monster_page_enters_and_waits_before_each_step(self):
        s, m = self.sym, self.mem
        steps = ("GuideLoadMonsterData", "GuideOpenMonsterSort", "GuideOpenMonsterList", "GuideFormatMonsterPage",
                 "GuideFormatAreaPage", "GuideFormatAreaMonsters", "GuidePlayProgram11", "GuidePlayProgram13",
                 "GuideFreeSprite", "GuideReadBank", "GuideFinishBank")
        self.stub_calls(*steps, "GuideOpenWindow", "GuideResetWindow", "GuideCloseWindow", "GuideUpdateWindow",
                        "GuideCreateSprite", "GuideSetSpriteRect", "GuideSetSpriteColor", "GuideSetCursorBounds",
                        "GuidePollCursor", "GuideCloseIfOpen", "GuidePlaySequence", "GuideFreeAllSprites",
                        "GuideSetMonsterHighlight", "GuideDrawHelpShade", "GuideInputType", "memset", "strcpy")

        # From the menu everything starts anew, from a monster the lists stay as they were.
        kept = ("g_MonsterCursor", "g_MonsterPage", "g_HeroCursor", "g_MonsterSort", "g_MonsterScroll")
        for page, value in (("g_MonsterDetailPage", 5), ("g_DataMenuPage", 0)):
            for name in kept:
                m.write32(s[name], 5)
            m.write16(s["g_PagerSelection"], 2)
            m.write32(s["g_PreviousPage"], s[page])
            self.calls.clear()
            self.call(s["GuideEnterMonsterPage"], 0, 0)
            self.assertEqual([m.read32(s[name]) for name in kept], [value] * len(kept))
            self.assertEqual(self.call(s["GuidePagerSelection"], 0), 2 if page == "g_MonsterDetailPage" else 0)
            self.assertEqual([n for n, _ in self.calls if n in steps],
                             ["GuideFormatMonsterPage"] if value else ["GuideFinishBank"])
            self.assertEqual(m.read32(s["g_MonsterInputDelay"]), 2)
        m.write16(s["g_GuideAudioState"], 0)
        for i in range(3):
            m.write32(s["g_Highlights"] + 20 * i, 1)
        self.calls.clear()
        self.call(s["GuideEnterMonsterPage"], 0, 0xFFFFFFFF)
        self.assertEqual([n for n, _ in self.calls].count("GuideCreateSprite"), 3)
        self.assertIn("GuideReadBank", [n for n, _ in self.calls])
        self.assertEqual([m.read32(s["g_Highlights"] + 20 * i) for i in range(3)], [0, 0, 0])

        # Each confirmed state shows the choice for eight frames.
        m.write16(s["g_Input1"], 0)
        m.write16(s["g_MenuSelection"], 0)
        for state, substate, step, after in ((99, 1, "GuideLoadMonsterData", 99), (100, 0, "GuidePlayProgram11", 1),
                                             (101, 0, "GuideOpenMonsterSort", 101), (102, 0, "GuideOpenMonsterList", 102),
                                             (103, 3, "GuidePlayProgram11", 3), (126, 0, "GuideFreeSprite", 0),
                                             (255, 1, "GuideFormatMonsterPage", 3), (511, 2, "GuideFormatAreaPage", 2)):
            with self.subTest(state=state):
                m.write32(s["g_MonsterState"], state)
                m.write32(s["g_MonsterSubstate"], substate)
                m.write32(s["g_MonsterDetailWait"], 0)
                self.calls.clear()
                for _ in range(8):
                    self.call(s["GuideUpdateMonsterLists"], 0)
                self.assertEqual([n for n, _ in self.calls if n in steps], [])
                self.call(s["GuideUpdateMonsterLists"], 0)
                self.assertIn(step, [n for n, _ in self.calls])
                self.assertEqual((m.read32(s["g_MonsterState"]), m.read32(s["g_MonsterDetailWait"])), (after, 0))
        m.write32(s["g_MonsterState"], 0)
        m.write16(s["g_Input1"], 0x40)
        self.stub_calls("GuideUpdateMonsterMenu")
        self.calls.clear()
        self.call(s["GuideUpdateMonsterLists"], 0)
        self.assertEqual([n for n, _ in self.calls if n in ("GuideFreeAllSprites", "GuideDrawHelpShade")],
                         ["GuideFreeAllSprites"])

    def test_shop_lists_take_names_from_the_item_pages(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideOpenWindow", "GuideResetWindow", "GuidePlayProgram10", "GuidePlayProgram13",
                        "GuideCloseIfOpen", "GuideReadTownItemPicture", "GuideFreeSprite", "GuideCloseWindow")

        def text(address):
            data = m.read_bytes(address, 1024)
            return data[:data.index(0)]

        def copy(dst, src, size, *_):
            m.write_bytes(dst, m.read_bytes(src, size).split(b"\0", 1)[0].ljust(size, b"\0"))
            return dst

        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val]) * size) or dst
        self.services[s["strncpy"]] = copy
        self.services[s["strcpy"]] = lambda dst, src, *_: m.write_bytes(dst, text(src) + b"\0") or dst
        self.services[s["strcat"]] = lambda dst, src, *_: m.write_bytes(dst + len(text(dst)), text(src) + b"\0") or dst
        self.services[s["strlen"]] = lambda src, *_: len(text(src))
        self.services[s["GuideInputType"]] = lambda *_: 0

        def fill(choices):
            m.write32(s["g_TownChoiceCount"], len(choices))
            for i, choice in enumerate(choices):
                m.write_bytes(s["g_TownChoices"] + 8 * i, struct.pack("<ihh", *choice))

        # A heading, two weapons of one line, armor and materia
        fill([(5, 0, 0), (0, 0, 0), (0, 0, 1), (1, 0, 0), (3, 0, 1)])
        self.call(s["GuideFormatTownChoices"])
        lines = text(s["g_MonsterTextBuf"]).decode("cp932").split("\n")
        self.assertEqual(len(lines), 5)
        self.assertIn("武器屋", lines[0])
        self.assertEqual([line.strip("　") for line in lines[1:]],
                         ["バスターソード", "ミスリルセイバー", "ブロンズバングル", "ちりょう"])
        # The heading cannot be chosen, and the picture is found by the place among all weapons.
        m.write8(s["g_FileOpen"], 0)
        m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", 0, 0))
        m.write32(s["g_TownChoiceCursor"], 1)
        for button, cursor in ((0x1000, 1), (0x4000, 2), (0x4000, 3), (0x4000, 4), (0x4000, 4), (0x1000, 3)):
            m.write16(s["g_Input1"], button)
            self.call(s["GuideUpdateTownSelect"])
            self.assertEqual(m.read32(s["g_TownChoiceCursor"]), cursor)
        # In a two-column list, moving up from the fourth row skips the heading in the third.
        fill([(4, 0, 0)] * 4 + [(5, 0, 23)] * 2 + [(0, 1, 2)] * 8)
        m.write32(s["g_TownChoiceCursor"], 6)
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_Input1"], 0)
        self.call(s["GuideUpdateTownSelect"])
        self.assertEqual((m.read32(s["g_MonsterClass"]), m.read32(s["g_MonsterIndex"])), (0, 18))
        for button, cursor in ((0x1000, 2), (0x2000, 3), (0x2000, 3), (0x8000, 2), (0x4000, 2)):
            m.write16(s["g_Input1"], button)
            self.call(s["GuideUpdateTownSelect"])
            self.assertEqual(m.read32(s["g_TownChoiceCursor"]), cursor)
        self.call(s["GuideFormatTownChoices"])
        self.assertEqual(text(s["g_MonsterTextBuf"]).count(b"\n"), 7)
        # A floor changes the town and is confirmed with another state.
        fill([(6, 9, 0), (6, 11, 1)])
        m.write32(s["g_TownChoiceCursor"], 1)
        m.write8(s["g_FileOpen"], 0)
        m.write16(s["g_Input1"], 0x20)
        self.call(s["GuideUpdateTownSelect"])
        self.assertEqual((m.read32(s["g_SelectedTown"]), m.read32(s["g_MonsterPageState"])), (11, 199))

    def test_shop_and_floor_pages_open_on_the_first_choice(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideFormatTownChoices", "GuideInitCursor", "GuideCreateSprite", "GuideSetSpriteRect",
                        "GuideSetSpriteColor", "memset")
        masks = []
        self.services[s["GuideSetTriggerMask"]] = lambda mask, *_: masks.append(mask) or 0

        def fill(kinds):
            m.write32(s["g_TownChoiceCount"], len(kinds))
            for i, kind in enumerate(kinds):
                m.write_bytes(s["g_TownChoices"] + 8 * i, struct.pack("<ihh", kind, 0, 0))

        for name, state, kinds, first in (("GuideEnterShop", 1, [5, 0], 1), ("GuideEnterShop", 1, [5, 5] + [0] * 12, 2),
                                          ("GuideEnterFloors", 0, [6, 6], 0)):
            fill(kinds)
            self.call(s[name], 0, 0xFFFFFFFF)
            self.assertEqual((m.read32(s["g_TownChoiceCursor"]), m.read32(s["g_MonsterPageState"]),
                              m.read16(s["g_PageFlags"])), (first, state, state))
        self.call(s["GuideLeaveShop"], 0)
        self.assertEqual(masks, [0, 0, 0, 0x40])

        # Only a moved cursor chooses, a heading never, and the button counts within the list.
        def point(x, y, button=0):
            m.write16(s["g_Input1"], button)
            m.write_bytes(s["g_Cursor"] + 4, struct.pack("<hh", x, y))
            idle = self.call(s["GuideUpdateTownChoiceInput"])
            return idle, m.read32(s["g_TownChoiceCursor"])

        m.write32(s["g_MonsterCursorX"], 0)
        m.write32(s["g_MonsterCursorY"], 0)
        fill([5, 5] + [0] * 12)
        m.write32(s["g_TownChoiceCursor"], 2)
        self.assertEqual(point(130, 32), (1, 2))
        self.assertEqual(point(300, 60), (1, 5))
        self.assertEqual(point(130, 60, 0x20), (0, 4))
        self.assertEqual(point(130, 128, 0x20), (1, 4))
        fill([0] * 3)
        self.assertEqual(point(300, 45), (1, 4))
        self.assertEqual(point(130, 45), (1, 1))
        # The original hit test includes the empty right cell of an odd two-column list.
        fill([0] * 13)
        self.assertEqual(point(300, 115, 0x20), (0, 13))

        # Back leaves the page only from the list itself.
        m.write32(s["g_MonsterPageState"], 1)
        self.assertEqual(self.call(s["GuideCancelShop"], 0, 0), 0)
        self.assertEqual(self.call(s["GuideCancelShop"], 0, 0), 1)

    def test_picture_cursor_accelerates_and_stops(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideSetCursorPos")
        cursor = s["g_Cursor"] + 4
        m.write_bytes(cursor, struct.pack("<hh", 440, 190))
        m.write16(s["g_Pad1"], 0x6000)
        for point in ((441, 191), (444, 194), (450, 199), (459, 206), (471, 215), (480, 216)):
            self.call(s["GuideUpdatePicture"], 0)
            self.assertEqual(struct.unpack("<hh", m.read_bytes(cursor, 4)), point)
        self.assertEqual(m.read32(s["g_GalleryStep"]), 5)
        m.write16(s["g_Pad1"], 0)
        self.call(s["GuideUpdatePicture"], 0)
        self.assertEqual(m.read32(s["g_GalleryStep"]), 0)

    def test_ride_help_sprite_uses_last_text_row(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuidePollCursor", "GuideOpenWindow", "GuideRefreshWindow", "GuideUpdateWindow",
                        "GuideSetSpriteColor", "GuideSetSpriteSecondaryColor")
        self.services[s["strcpy"]] = lambda dst, *_: dst
        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val]) * size) or dst
        self.services[s["GuideCreateSprite"]] = lambda *_: 3
        m.write32(s["g_ActorCount"], 0)
        m.write16(s["g_Input1"], 0x100)
        m.write16(s["g_RideHelpList"] + 36, 18)
        m.write16(s["g_RideHelpList"] + 0x6C + 0x22, 3)
        self.call(s["GuideUpdateRide"])
        self.assertEqual(m.read32(s["g_RideWindowOpen"]), 1)
        self.assertEqual(m.read16(s["g_Sprites"] + 2), 3)
        self.assertEqual(struct.unpack("<hhI", m.read_bytes(s["g_RideSpriteSpec"] + 8, 8)), (16, 4, 0))
        slot = s["g_SpriteSlots"] + 3 * 132
        self.assertEqual(struct.unpack("<4h", m.read_bytes(slot + 84, 8)), (-196, -92, 160, 60))

    def test_vehicle_motion_commands_and_loop(self):
        s, m = self.sym, self.mem
        motion, obj, model, node, file = 0x80104000, 0x80104100, 0x80104200, 0x80104300, 0x80104400
        m.write32(obj, model)
        m.write32(model + 4, node)
        m.write32(obj + 68, s["GuideSetObjectPosition"])
        m.write32(obj + 76, s["GuideMoveObject"])
        # Two commands at time 7, a relative displacement at time 8 and an end marker.
        words = (3 << 16, 8, 2 << 16, 7, 0x01080005, 0x04810005, 30, 40, 50,
                 1 << 16, 8, 0x04910005, 3, 0xFFFFFFFE, 1, 0, 9)
        m.write_bytes(file, struct.pack("<17I", *words))
        self.stub_calls("GsInitCoordinate2")
        self.call(s["GuideInitMotion"], motion, obj, file, 0, 1, 0)
        self.assertEqual(m.read32(model + 12), 0xFFFFFFFF)
        self.call(s["GuideUpdateMotion"], motion)
        self.assertEqual(self.call(s["GuideFindMotionObject"], motion, 5), obj)
        self.assertEqual(self.read_matrix(node + 4)[1], (30, 40, 50))
        self.call(s["GuideUpdateMotion"], motion)
        self.assertEqual(m.read32(motion + 4), 8)
        self.call(s["GuideUpdateMotion"], motion)
        self.assertEqual(self.read_matrix(node + 4)[1], (33, 38, 51))
        self.call(s["GuideUpdateMotion"], motion)
        self.assertEqual(m.read32(motion + 4), 7)
        self.assertEqual(m.read32(motion + 28), file + 8)
        # Original quirk: removal looks for an empty slot and leaves a full list alone.
        self.call(s["GuideRemoveMotionObject"], motion, 5)
        self.assertEqual(self.call(s["GuideFindMotionObject"], motion, 5), obj)

    def test_movie_path_frame_and_audio(self):
        s, m = self.sym, self.mem
        movie = s["g_HeroMovie"]
        self.stub_calls("GuideSuspendSource", "GuideResumeSource", "SsSetMVol", "SsSetSerialVol", "CdSync")

        def copy(dst, src, *_):
            size = 0
            while m.read8(src + size):
                size += 1
            m.write_bytes(dst, m.read_bytes(src, size + 1))
            return dst

        def append(dst, src, *_):
            end = dst
            while m.read8(end):
                end += 1
            copy(end, src)
            return dst

        def stream(path, start, end, skip_buttons):
            # The disc stores a versioned path and the player appends a second version.
            expected = b"\\STR\\PP07FFD.STR;1;1\0"
            self.assertEqual(m.read_bytes(path, len(expected)), expected)
            self.assertEqual((start, end, skip_buttons), (1, 375, 64))
            self.assertEqual(m.read16(s["g_StreamLeft"]), 97)
            self.assertEqual(m.read16(s["g_StreamRight"]), 97)
            m.write32(s["g_StreamFrame"], 376)
            return 0

        self.services[s["strcpy"]] = copy
        self.services[s["strcat"]] = append
        self.services[s["GuideStreamMovie"]] = stream
        m.write16(s["g_MovieVolume"], 97)
        m.write8(s["g_GuideMasterVolume"], 81)
        m.write32(movie + 4, 1)
        m.write32(movie + 8, 375)
        self.call(s["GuidePlayMovie"], movie, 64, 0, 8, 320, 224, 0, 0, 1, 1)
        self.assertEqual(m.read32(s["g_MovieResult"]), 376)
        self.assertEqual([a[:2] for n, a in self.calls if n == "SsSetMVol"], [(97, 97), (81, 81)])
        self.assertEqual([n for n, _ in self.calls],
                         ["SsSetMVol", "GuideSuspendSource", "DrawSync", "SsSetSerialVol"] + ["VSync"] * 10 +
                         ["CdSync", "ResetGraph", "SsSetMVol"] + ["VSync"] * 10 + ["CdSync", "GuideResumeSource"])

    def test_detail_movie_selection_and_restore(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideSuspendSource", "GuideStopSequence", "GuidePlayMovie", "GuidePlaySequence",
                        "GuideResumeSource", "GuideReadWholeFile", "GuideOpenArchive", "GuideSeekFile",
                        "GuideReadArchiveSync", "GuideCloseFile", "GuideLoadTimSync", "GuideFormatHeroDetail",
                        "GuideFormatSummonDetail", "GuideUpdateWindow")
        self.services[s["GuideInputType"]] = lambda *_: 0
        m.write16(s["g_GuideSequence"], 7)
        m.write32(s["g_DetailPage"], 1)
        for group, index, clip in (("Hero", 0, (1, 375)), ("Hero", 8, (2710, 3430)),
                                   ("Summon", 8, (2160, 2445)), ("Summon", 9, (2460, 2850)),
                                   ("Summon", 17, (6270, 7440))):
            hero = group == "Hero"
            update = s[f"GuideUpdate{group}Detail"]
            movie = s[f"g_{group}Movie"]
            m.write32(s["g_HeroCursor" if hero else "g_SublistCursor"], index)
            m.write16(s["g_Input1"], 0x800)
            self.call(update)
            self.assertEqual(m.read32(s["g_DetailState"]), 64)
            m.write16(s["g_Input1"], 0)
            self.calls.clear()
            for _ in range(8):
                self.call(update)
            self.assertEqual(m.read32(s["g_MonsterDetailWait"]), 8)
            self.assertEqual([n for n, _ in self.calls], ["GuideUpdateWindow"] * 16)
            self.calls.clear()
            self.call(update)
            self.assertEqual([n for n, _ in self.calls], [
                "GuideSuspendSource", "GuideStopSequence", "ClearImage", "DrawSync", "GuidePlayMovie",
                "ClearImage", "DrawSync", "GuidePlaySequence", "GuideResumeSource", "GuideReadWholeFile",
                "GuideOpenArchive", "GuideSeekFile", "GuideReadArchiveSync", "GuideCloseFile", "GuideLoadTimSync",
                f"GuideFormat{group}Detail", "GuideUpdateWindow", "GuideUpdateWindow"])
            args = dict(self.calls)
            self.assertEqual(args["GuidePlayMovie"], (movie, 64, 0, 8))
            self.assertEqual(struct.unpack("<2I", m.read_bytes(movie + 4, 8)), clip)
            path = b"\\STR\\PP07FFD.STR;1" if hero else b"\\STR\\PP07FFB.STR;1"
            self.assertEqual(m.read_bytes(m.read32(movie), len(path)), path)
            self.assertEqual(args["GuidePlaySequence"][:3], (7, 98, 98))
            archive = s["g_HeroArchiveName"] if hero else s["g_SublistArchives"] + 32 * (index // 9)
            self.assertEqual(args["GuideOpenArchive"][0], archive)
            self.assertEqual(args[f"GuideFormat{group}Detail"][0], 1)
            self.assertEqual(m.read32(s["g_DetailState"]), 0)
            self.assertEqual(m.read32(s["g_MonsterDetailWait"]), 0)

    def test_last_hero_has_no_movie(self):
        s, m = self.sym, self.mem
        self.stub_calls("GuideUpdateWindow", "GuidePollCursor")
        self.services[s["GuideInputType"]] = lambda *_: 1
        m.write32(s["g_HeroCursor"], 9)
        m.write16(s["g_Input1"], 0x800)
        self.call(s["GuideUpdateHeroDetail"])
        self.assertEqual(m.read32(s["g_DetailState"]), 99)
        self.assertEqual(m.read32(s["g_DetailAction"]), 3)
        self.assertEqual(m.read32(s["g_DetailPage"]), 1)
        # A click in the movie button also requests playback on entries with clips.
        m.write32(s["g_DetailState"], 0)
        m.write32(s["g_HeroCursor"], 8)
        m.write16(s["g_Input1"], 0x20)
        m.write16(s["g_Cursor"] + 4, 431)
        m.write16(s["g_Cursor"] + 6, 105)
        self.call(s["GuideUpdateHeroDetail"])
        self.assertEqual(m.read32(s["g_DetailState"]), 64)

    def test_monster_detail_update_and_hero_toggle(self):
        s, m = self.sym, self.mem
        for name in ("GuideUpdateWindow", "GuideCloseWindow", "GuideFreeSprite", "GuideShowSprite",
                     "GuidePlayProgram11", "GuidePlayProgram13", "GuideGoBack", "GuideSetTriggerMask",
                     "GuideFormatMonsterDetail"):
            self.services[s[name]] = lambda *a, n=name: self.calls.append((n, a)) or 0
        self.services[s["GuideInputType"]] = lambda *_: 4

        # Confirm cycles g_DetailPage 4 -> 0 and schedules action 3, then executes immediately on pad type 4.
        m.write32(s["g_DetailState"], 0)
        m.write32(s["g_DetailHidden"], 0)
        m.write32(s["g_DetailPage"], 4)
        m.write16(s["g_Cursor"] + 4, 100)
        m.write16(s["g_Cursor"] + 6, 100)
        m.write16(s["g_Input1"], 0x0020)
        self.call(s["GuideUpdateMonsterDetail"])
        self.assertEqual((m.read32(s["g_DetailState"]), m.read32(s["g_DetailAction"]), m.read32(s["g_DetailPage"])),
                         (99, 3, 0))
        self.calls.clear()
        self.call(s["GuideUpdateMonsterDetail"])
        self.assertEqual(m.read32(s["g_DetailState"]), 0)
        self.assertIn(("GuideFormatMonsterDetail", (0,)), [(n, a[:1]) for n, a in self.calls])

        # Cancel restores cursor coordinates and returns via GuideGoBack with trigger mask 0x40.
        m.write32(s["g_PrevCursorX"], 210)
        m.write32(s["g_PrevCursorY"], 88)
        m.write16(s["g_Input1"], 0x0040)
        self.calls.clear()
        self.call(s["GuideUpdateMonsterDetail"])
        self.assertEqual((m.read16(s["g_Cursor"] + 4), m.read16(s["g_Cursor"] + 6)), (210, 88))
        self.assertIn("GuideGoBack", [n for n, _ in self.calls])
        self.assertIn(("GuideSetTriggerMask", (0x40,)), [(n, a[:1]) for n, a in self.calls])

        for x, y, expected in ((431, 105, 1), (471, 127, 1), (430, 105, 0), (472, 105, 0), (450, 128, 0)):
            m.write16(s["g_Cursor"] + 4, x)
            m.write16(s["g_Cursor"] + 6, y)
            self.assertEqual(self.call(s["GuideHitTestHeroToggle"]), expected)

    def test_hero_and_summon_detail_formatting(self):
        s, m = self.sym, self.mem
        for name in ("GuideOpenWindow", "GuideCloseWindow", "GuideResetWindow"):
            self.services[s[name]] = lambda *a, n=name: self.calls.append((n, a)) or 0

        def cstr(addr):
            out = bytearray()
            while (b := m.read8(addr)) != 0:
                out.append(b)
                addr += 1
            return bytes(out)

        self.services[s["memset"]] = lambda dst, val, size, *_: m.write_bytes(dst, bytes([val & 0xFF]) * size) or dst
        self.services[s["strcat"]] = lambda dst, src, *_: m.write_bytes(dst + len(cstr(dst)), cstr(src) + b"\0") or dst

        hero_base = 0x801F8000
        m.write32(s["g_HeroData"], hero_base)
        m.write32(s["g_HeroCursor"], 0)
        m.write_bytes(hero_base, bytes(418))
        for off, text in ((0, "クラウド"), (32, "21"), (38, "173"), (46, "AB"), (52, "8/11"), (64, "ニブルヘイム"),
                          (82, "剣"), (98, "元ソルジャー"), (354, "詳細２")):
            m.write_bytes(hero_base + off, text.encode("cp932") + b"\0")
        self.call(s["GuideFormatHeroDetail"], 0)
        hero0 = cstr(s["g_MonsterTextBuf"]).decode("cp932")
        self.assertIn("クラウド", hero0)
        self.assertIn("ニブルヘイム", hero0)
        self.call(s["GuideFormatHeroDetail"], 2)
        self.assertEqual(cstr(s["g_MonsterTextBuf"]).decode("cp932"), "詳細２")

        summon_base = 0x801F8400
        m.write32(s["g_SublistData"], summon_base)
        m.write32(s["g_SublistCursor"], 1)
        entry = summon_base + 284
        m.write_bytes(entry, bytes(284))
        for off, text in ((0, "シヴァ"), (22, "ダイアモンドダスト"), (44, "冷気"), (64, "32"), (72, "30"), (84, "氷の精霊")):
            m.write_bytes(entry + off, text.encode("cp932") + b"\0")
        self.call(s["GuideFormatSummonDetail"], 0)
        summon0 = cstr(s["g_MonsterTextBuf"]).decode("cp932")
        self.assertIn("シヴァ", summon0)
        self.assertIn("ダイアモンドダスト", summon0)
        self.assertIn("基本攻撃力", summon0)
        self.call(s["GuideFormatSummonDetail"], 1)
        self.assertEqual(cstr(s["g_MonsterTextBuf"]).decode("cp932"), "氷の精霊")

    def test_view_scaling(self):
        s, m = self.sym, self.mem
        self.use_display()
        view, scaled = 0x80100000, 0x80100100
        # The largest coordinate, of either sign, keeps 15 bits.
        for largest, shift in ((0, 0), (32767, 0), (32768, 1), (-32768, 1), (-65536, 2), (0x12345678, 14)):
            for i in range(6):
                values = [-9, 5, -3, 7, 100, -100]
                values[i] = largest
                m.write_bytes(view, struct.pack("<6i", *values))
                self.assertEqual(self.call(s["GuideViewExtent"], view), max(map(abs, values)))
                self.call(s["GuideScaleView"], view, scaled)
                self.assertEqual(struct.unpack("<6i", m.read_bytes(scaled, 24)), tuple(v >> shift for v in values))
        for value, bits in ((0, 0), (1, 1), (255, 8), (256, 9), (0x7FFFFFFF, 31), (0xFFFFFFFF, 0)):
            self.assertEqual(self.call(s["GuideBitLength"], value), bits)

    def test_rotations(self):
        s, m = self.sym, self.mem
        self.use_display()
        matrix = 0x80100000
        self.write_matrix(s["g_IdentityMatrix"], IDENTITY)
        for degrees, cosine, sine in ((0, 4096, 0), (90, 0, 4096), (180, -4096, 0), (-90, 0, -4096)):
            self.write_matrix(matrix, IDENTITY, (1, 2, 3))
            self.call(s["GuideRotateRoll"], matrix, degrees * 4096)
            self.assertEqual(self.read_matrix(matrix),
                             ((cosine, -sine, 0, sine, cosine, 0, 0, 0, 4096), (1, 2, 3)))
        for axis, expected in (("x", (4096, 0, 0, 0, 3, -2, 0, 2, 3)), ("y", (3, 0, 2, 0, 4096, 0, -2, 0, 3)),
                               ("z", (3, -2, 0, 2, 3, 0, 0, 0, 4096)), ("w", IDENTITY), ("{", IDENTITY)):
            for name in {axis, axis.upper()}:
                m.write_bytes(matrix, b"\x7f" * 32)
                self.call(s["GuideAxisMatrix"], matrix, 2, 3, ord(name))
                self.assertEqual(self.read_matrix(matrix), (expected, (0, 0, 0)))

    def test_node_tree(self):
        s, m = self.sym, self.mem
        self.use_display()
        root, child, leaf, result = 0x80100000, 0x80100100, 0x80100200, 0x80100300
        turn = (0, -4096, 0, 4096, 0, 0, 0, 0, 4096)

        def move(node, x, updated):
            m.write32(node, updated)
            self.write_matrix(node + 4, turn if node == root else IDENTITY, (x, 0, 0))

        def world(node, frame):
            m.write32(s["g_FrameNumber"], frame)
            self.call(s["GuideNodeToWorld"], node, result)
            self.assertEqual(self.read_matrix(result), self.read_matrix(node + 36))
            self.assertEqual(self.read_matrix(result)[0], turn)
            return self.read_matrix(result)[1]

        for node, parent, x in ((root, 0, 100), (child, root, 10), (leaf, child, 1)):
            move(node, x, 0)
            m.write32(node + 72, parent)
        # The root turns the offsets of its descendants from x to y.
        self.assertEqual(world(leaf, 5), (100, 11, 0))
        self.assertEqual([m.read32(node) for node in (root, child, leaf)], [5, 5, 5])
        self.assertEqual(self.read_matrix(child + 36)[1], (100, 10, 0))
        # Without a request a moved node keeps its old result, in the same frame and in the next one.
        move(child, 20, 5)
        self.assertEqual(world(leaf, 5), (100, 11, 0))
        self.assertEqual(world(leaf, 6), (100, 11, 0))
        self.assertEqual(m.read32(leaf), 5)
        # A request on the middle node reaches the leaf, but does not evaluate the root again.
        move(root, 200, 5)
        move(child, 20, 0)
        self.assertEqual(world(leaf, 7), (100, 21, 0))
        self.assertEqual([m.read32(node) for node in (root, child, leaf)], [5, 7, 7])
        move(root, 200, 0)
        self.assertEqual(world(leaf, 8), (200, 21, 0))
        # A result of this frame is the start for the nodes below it.
        move(leaf, 3, 0)
        self.assertEqual(world(leaf, 8), (200, 23, 0))

        self.write_matrix(s["g_ViewMatrix"], IDENTITY, (0, 0, 500))
        self.call(s["GsGetLs"], leaf, result)
        self.assertEqual(self.read_matrix(result), (turn, (200, 23, 500)))
        self.assertEqual(self.read_matrix(leaf + 36)[1], (200, 23, 0))

    def test_anim_picture_offsets_and_frame_modes(self):
        s, m = self.sym, self.mem
        anim, data = 0x80104000, 0x80105000
        # The two pictures have different numbers of 44-byte sprites.
        m.write_bytes(data, struct.pack("<IHH", 0, 2, 2) + struct.pack("<HBBhh", 1, 2, 0, 0, 0)
                      + struct.pack("<HBBhh", 0, 1, 0, 0, 0))
        first = data + 24
        second = first + 4 + 2 * 44
        m.write32(first, 2)
        m.write32(second, 1)
        self.call(s["GuideInitAnim"], anim, data)
        self.assertEqual((m.read32(anim + 4), m.read32(anim + 8)), (first, second))
        self.assertEqual(self.call(s["GuideAnimPicture"], anim, 1), second)
        self.assertEqual(m.read32(anim + 252), s["GuideAdvanceAnim"])
        self.assertEqual(m.read16(anim + 228), 0xFFFF)
        self.call(s["GuideSetAnimTexture"], anim, 7)
        self.call(s["GuideReplaceAnimTexture"], anim, 7, 11)
        for sprite in (first + 4, first + 48, second + 4):
            self.assertEqual(m.read16(sprite + 20), 11)

        def state():
            return (m.read16(anim + 214), m.read16(anim + 212), m.read8(anim + 222), m.read16(anim + 224))

        self.assertEqual(state(), (0, 1, 2, 0))
        for mode, expected in ((0, (0, 1, 1, 0)), (0, (1, 0, 1, 0)), (0, (1, 0, 1, 0)),
                               (1, (0, 1, 2, 0)), (3, (0, 1, 1, 0)), (3, (1, 0, 1, 0)),
                               (2, (1, 0, 1, 1)), (2, (1, 0, 1, 1))):
            self.call(s["GuideAdvanceAnim"], anim, mode)
            self.assertEqual(state(), expected)
        self.assertEqual(m.read16(anim + 230), 8)
        # The callback takes a word, but both lookups use the stored 16-bit frame.
        self.call(m.read32(anim + 256), anim, 0x10000)
        self.assertEqual(state(), (0, 1, 2, 1))

    def test_page_palette_fade(self):
        s, m = self.sym, self.mem
        page, images, config, buffer = 0x80104000, 0x80105000, 0x80106000, 0x80107000
        m.write32(s["g_CurrentPage"], page)
        m.write32(s["g_GuideConfig"], config)
        m.write_bytes(config + 16, struct.pack("<II", buffer, 1024))
        m.write_bytes(page + 8, struct.pack("<Ih", images, 3))
        for i, flags in enumerate((2, 4, 12)):
            m.write_bytes(images + i * 20, struct.pack("<hhII4h", 0, flags, 0, 0, 0, 0, i * 256, 480))

        def store(rect, colors, *_):
            self.assertEqual(struct.unpack("<4h", m.read_bytes(rect, 8)), (256, 481, 256, 1))
            self.assertEqual(colors, buffer + 512)
            m.write_bytes(colors, struct.pack("<4H", 0, 0x8000, 0x421, 0xFFFF) + bytes(504))
            return 0

        self.services[s["StoreImage"]] = store
        self.stub_calls("LoadImage", "DrawSync")
        m.write32(s["g_FadeLevel"], 31)
        self.call(s["GuideFadePage"], 15)
        self.assertEqual([name for name, _ in self.calls], ["DrawSync", "DrawSync", "LoadImage", "DrawSync"])
        rect, colors = self.calls[2][1][:2]
        self.assertEqual(struct.unpack("<4h", m.read_bytes(rect, 8)), (256, 480, 256, 1))
        self.assertEqual(struct.unpack("<4H", m.read_bytes(colors, 8)), (0, 0x8001, 1, 0xBDEF))
        self.calls.clear()
        self.call(s["GuideFadePage"], 15)
        self.assertEqual([name for name, _ in self.calls], ["DrawSync"])

    def test_page_selection_stops_at_both_ends(self):
        s, m = self.sym, self.mem
        page = 0x80104000
        for routine, previous, following in (("GuideSelectSideways", 0x8000, 0x2000),
                                             ("GuideSelectUpDown", 0x1000, 0x4000)):
            for count, initial, buttons, expected in ((0, 0, following, 0), (3, 0, previous, 0),
                                                      (3, 2, following, 2), (3, 2, previous, 1),
                                                      (3, 0, following, 1), (3, 0, previous | following, 1)):
                with self.subTest(routine=routine, count=count, initial=initial, buttons=buttons):
                    m.write16(page + 20, count)
                    m.write16(s["g_PageFlags"], initial)
                    m.write16(s["g_Input1"], buttons)
                    self.call(s[routine], page)
                    self.assertEqual(m.read16(s["g_PageFlags"]), expected)

    def test_voice_cd_commands_and_filter(self):
        s, m = self.sym, self.mem
        names, records, name = 0x80104000, 0x80105000, 0x80106000
        position = b"\x12\x34\x56"
        m.write_bytes(name, b"VOICE.XA;1\0")
        m.write32(names, name)
        self.call(s["GuideIndexFiles"], names, records, 1)
        m.write_bytes(records, position)
        self.services[s["strstr"]] = lambda text, pattern, *_: text if pattern == name else 0
        self.stub_calls("SsSetSerialAttr", "SsSetSerialVol", "CdSync")
        commands = []

        def control(command, param, *_):
            size = {0x15: 3, 6: 3, 14: 1, 13: 2}[command]
            commands.append((command, m.read_bytes(param, size) if param else None))
            return 1

        self.services[s["CdControlB"]] = control
        self.services[s["CdControl"]] = control
        self.call(s["GuideSeekVoice"], name)
        self.assertEqual(commands, [(0x15, position)])
        for seek, start in ((0, [(6, position)]), (1, [(0x15, position), (6, None)])):
            self.calls.clear()
            commands.clear()
            self.assertEqual(self.call(s["GuidePlayFile"], name, 0x103, seek), 0)
            self.assertEqual([n for n, _ in self.calls], ["SsSetSerialAttr", "SsSetSerialVol", "CdSync"])
            self.assertEqual(commands, start + [(14, b"\xc9"), (13, b"\x01\x03")])

    def test_caption_frame_and_pointer(self):
        s, m = self.sym, self.mem
        moves = []

        def copy(rect, x, y, _):
            moves.append((struct.unpack("<4h", m.read_bytes(rect, 8)), x, y))
            self.calls.append(("MoveImage", ()))
            return 0

        self.services[s["MoveImage"]] = copy
        m.write32(s["g_Height"], 240)
        # At exactly 232 the pointer stays centered. One pixel later it follows the bottom edge.
        for caption_y, offset in ((120, 24), (208, 24), (209, 17), (230, 38)):
            moves.clear()
            self.calls.clear()
            self.call(s["GuideSetCaption"], 320, 100, 8, 24, 16, 32, caption_y, 0, 0)
            self.call(s["GuideClearCaption"], 3, 2)
            self.assertEqual([n for n, _ in self.calls], ["DrawSync"] + ["MoveImage", "DrawSync"] * 21)
            expected = []
            for x, width, dest in ((8, 6, 320), (14, 4, 326), (18, 4, 338)):
                if x == 18:
                    expected.extend([((326, 100, 4, 48), at, 100) for at in (330, 334)])
                for row, y in enumerate((24, 32, 32, 32, 32, 48)):
                    expected.append(((x, y, width, 8), dest, 100 + 8 * row))
            self.assertEqual(moves, expected + [((8, 40, 6, 8), 320, 100 + offset)])

    def test_long_matrix_product_and_position(self):
        s, m = self.sym, self.mem
        obj, model, node = 0x80104000, 0x80104100, 0x80104200
        left, right, temp = 0x80104300, 0x80104400, 0x80104500
        m.write32(obj, model)
        m.write32(model + 4, node)
        m.write32(node, 17)
        self.call(s["GuideSetObjectPosition"], obj, 30, 20, 10)
        self.assertEqual(m.read32(node), 0)
        m.write32(node, 18)
        self.call(s["GuideMoveObject"], obj, 5, -30, 3)
        self.assertEqual(m.read32(node), 0)
        self.write_matrix(temp, (0, -4096, 0, 4096, 0, 0, 0, 0, 4096))
        self.call(s["GuideToLongMatrix"], left, temp)
        self.assertEqual(m.read32(left + 12), 1 << 30)
        self.write_matrix(temp, (4096, 0, 0, 0, 0, -4096, 0, 4096, 0))
        self.call(s["GuideToLongMatrix"], right, temp)
        self.call(s["GuideMulLongMatrix"], left, right)
        self.call(s["GuideFromLongMatrix"], node + 4, left)
        self.assertEqual(self.read_matrix(node + 4), ((0, 0, 4096, 4096, 0, 0, 0, 4096, 0), (35, -10, 13)))
        # Each operand loses its low bits before multiplication, including negative values.
        self.assertEqual(self.call(s["GuideMulLong"], -1, 0xFFFF), 0xFFFFFFFF)

    def test_tmd_run_lengths_include_flags_and_transparency(self):
        s, m = self.sym, self.mem
        model, objects, prim = 0x80104000, 0x80104100, 0x80104200
        # The second object contains two flat triangles, one transparent triangle and two gradients.
        m.write_bytes(objects + 28, struct.pack("<7I", 0, 0, 0, 0, prim, 5, 0))
        for offset, mode, flags in ((0, 0x20, 0), (16, 0x20, 0), (32, 0x22, 0), (48, 0x22, 4), (72, 0x22, 4)):
            m.write_bytes(prim + offset, struct.pack("<HBB", 0x1234, flags, mode))
        self.call(s["GsLinkObject4"], objects, model, 1)
        self.assertEqual(m.read32(model + 8), objects + 28)
        self.assertEqual([m.read16(prim + i) for i in (0, 16, 32, 48, 72)], [2, 0x1234, 1, 2, 0x1234])

    def test_gradient_triangle_to_ordering_table(self):
        s, m = self.sym, self.mem
        model, tmd, prim, vertices = 0x80104000, 0x80104100, 0x80104200, 0x80104300
        packet, table, tags, scratch = 0x80105000, 0x80106000, 0x80107000, 0x1F800000
        m.write32(model, 1 << 6)  # no lighting
        m.write_bytes(tmd, struct.pack("<7I", vertices, 3, 0, 0, prim, 1, 0))
        colors = (0x300000FF, 0x0000FF00, 0x00FF0000)
        m.write_bytes(prim, struct.pack("<HBB3I6H", 0, 4, 0x30, *colors, 0, 0, 0, 1, 0, 2))
        for i, (x, y) in enumerate(((0, 0), (32, 0), (0, 32))):
            m.write_bytes(vertices + 8 * i, struct.pack("<4h", x, y, 256, 0))
        self.call(s["GsLinkObject4"], tmd, model, 0)
        m.write32(table + 4, tags)
        # GsSortObject4J uses the program's table. Install the linked unlit gradient routine.
        m.write32(s["GsFCALL4"] + 4 * (64 + 3 + 2), s["GsTMDfastG3GNL"])
        gte = GTE()
        for reg in (0, 2, 4):
            gte.write_cr(reg, 4096)
        gte.write_cr(26, 256)
        gte.write_cr(29, 0x555)
        tag = tags + 4 * (255 >> 2)
        for last, visible in ((2, True), (1, False)):
            # Swap the final corners to cull the back face.
            m.write16(prim + 22, 3 - last)
            m.write16(prim + 26, last)
            m.write32(tag, 0x123456)
            m.write32(s["g_PacketCursor"], packet)
            self.call(s["GsSortObject4J"], model, table, 2, scratch, gte=gte)
            self.assertEqual(m.read32(s["g_PacketCursor"]), packet + 28 * visible)
            self.assertEqual(m.read32(tag), (packet & 0xFFFFFF) if visible else 0x123456)
            if visible:
                self.assertEqual(struct.unpack("<7I", m.read_bytes(packet, 28)),
                                 (0x06123456, colors[0], 0, colors[1], 32, colors[2], 32 << 16))

    def test_sort_object_divided_gouraud_quad(self):
        s, m = self.sym, self.mem
        model, tmd, prim, scratch = 0x80104000, 0x80104100, 0x80104200, 0x80104300
        vertices, normals, packet, table = 0x80105000, 0x80106000, 0x80107000, 0x80108000
        m.write32(model + 8, tmd)
        m.write_bytes(tmd, struct.pack("<6I", vertices, 4, normals, 4, prim, 1))
        m.write_bytes(prim, struct.pack("<HBB", 1, 0, 0x3A))
        m.write32(s["g_ScreenWidth"], 512)
        m.write32(s["g_ScreenHeight"], 240)
        m.write32(s["g_PacketCursor"], packet)

        def divide(*args):
            self.calls.append(("divide", args))
            return packet + 40

        # Use the disc's dispatch table. The transparency bit in the opcode does not change the kind.
        self.services[s["GsTMDdivG4LFG"]] = divide
        m.write32(model, 0x80000000)
        self.call(s["GsSortObject4"], model, table, 1, scratch)
        self.assertEqual(self.calls, [])
        self.assertEqual(m.read32(s["g_PacketCursor"]), packet)
        m.write32(model, (1 << 30) | (2 << 9) | (1 << 5) | (1 << 3))
        self.call(s["GsSortObject4"], model, table, 1, scratch)
        self.assertEqual(self.calls, [("divide", (prim, vertices, normals, packet))])
        self.assertEqual(m.read32(s["GsTON"]), 1)
        self.assertEqual(m.read32(s["g_PacketCursor"]), packet + 40)
        self.assertEqual(struct.unpack("<3I", m.read_bytes(scratch, 12)), (2, 512, 240))

    def test_voice_caption_width_and_duration(self):
        s, m = self.sym, self.mem
        voice, text = 0x80104000, 0x80105000
        self.stub_calls("GuideReadClock", "GuidePlayFile", "GuideClearCaption", "GuidePutText")
        m.write32(s["g_VoiceFadeIn"], 16)
        m.write32(s["g_VoiceFadeOut"], 32)
        m.write32(s["g_Width"], 512)
        m.write32(s["g_Height"], 240)
        name = 0x80106000
        m.write_bytes(name, b"VOICE.XA;1\0")
        for length, file, widths in ((27, 0, [0]), (28, name, [256, 8])):
            # The last strip uses width % 256 even when its width is exactly 256.
            self.calls.clear()
            m.write32(s["g_VoiceState"], 0)
            m.write_bytes(voice, struct.pack("<IhhI", file, 3, 100, text))
            m.write_bytes(text, b"A" * length + b"\0")
            self.call(s["GuidePlayVoice"], voice, 1)
            self.assertEqual(m.read32(s["g_CaptionSprites"]), len(widths))
            self.assertEqual([m.read16(s["g_VoiceSprites"] + 36 * i + 8) for i in range(len(widths))], widths)
            self.assertEqual(m.read32(s["g_CountdownA"]), 148)
            self.assertEqual(m.read32(s["g_VoiceEnd"]), 148)
            self.assertEqual([a[:3] for name, a in self.calls if name == "GuidePlayFile"],
                             [(name, 3, 1)] if file else [])

    def test_divide_gouraud_quad(self):
        s, m = self.sym, self.mem
        prim, vertices, normals, packet = 0x80101000, 0x80102000, 0x80103000, 0x80104000
        ot, div = 0x80105000, 0x80106000
        self.assertNotEqual(s["GsTMDdivG4LFG"], s["dmyGsTMDdivG4LFG"])
        m.write_bytes(prim, struct.pack("<4BI8H", 0, 0, 0, 0x38, 0x808080, 0, 3, 1, 2, 2, 1, 3, 0))
        m.write_bytes(vertices, bytes(range(32)))
        m.write32(s["GsTON"], 1)
        self.stub_calls("RotTransPers", "ReadSZfifo4", "NormalColorDpq")
        self.services[s["RCpolyG4A"]] = lambda *a: self.calls.append(("divide", a)) or packet + 40
        for visible in (0, 1):
            self.calls.clear()
            self.services[s["RotAverageNclipColorDpq3_1"]] = lambda *_: visible
            end = self.call(s["GsTMDdivG4LFG"], prim, vertices, normals, packet, 1, 0, ot, div)
            self.assertEqual(end, packet + 40 * visible)
            for i in range(4):
                corner = div + 24 + i * 24
                self.assertEqual(m.read32(div + 240 + i * 4), corner)
                self.assertEqual(m.read_bytes(corner, 8), m.read_bytes(vertices + 8 * (3 - i), 8))
            if visible:
                self.assertEqual([n for n, _ in self.calls], ["RotTransPers", "ReadSZfifo4", "NormalColorDpq", "divide"])
                self.assertEqual(self.calls[2][1][:2], (normals + 24, prim + 4))
                self.assertEqual(self.calls[3][1], (packet, div, 0, div + 120))
                self.assertEqual(m.read8(div + 19), 0x3A)
            else:
                self.assertEqual(self.calls, [])

    def test_missing_polygon_routines(self):
        s, m = self.sym, self.mem
        self.use_display()
        names = [name for name in self.functions if re.match("dmyGs(Prst|TMDdiv|TMDfast)", name)]
        self.assertEqual(len(names), 108)
        for name in names:
            self.calls.clear()
            for packets in (0x80101000, 0x80102000):
                # Without light the packets take the place of the normals. The preset routines and TNF3 differ.
                unlit = re.match("dmyGsTMD(div|fast)T?N[FG]", name) and name != "dmyGsTMDdivTNF3"
                args = (packets, 0) if unlit else (0, packets)
                self.assertEqual(self.call(s[name], 0x80100000, 0, *args), packets, name)
            (called, args), = self.calls
            self.assertEqual(called, "printf")
            self.assertEqual(m.read_bytes(args[0], 16).split(b"\0")[0].decode(), name[5:] + "\n")

    def capture_uploads(self):
        """Record each image as its rectangle and its rows of 32-bit words."""
        s, m = self.sym, self.mem
        uploads = []

        def load(rect, pixels, *_):
            x, y, w, h = struct.unpack("<4h", m.read_bytes(rect, 8))
            words = struct.unpack(f"<{w // 2 * h}I", m.read_bytes(pixels, w * h * 2))
            uploads.append(((x, y, w, h), [words[i * w // 2 : (i + 1) * w // 2] for i in range(h)]))
            return 0

        self.services[s["LoadImage"]] = load
        self.services[s["DrawSync"]] = lambda *_: 0
        return uploads

    def test_half_glyph_expansion_adds_one_empty_row(self):
        s, m = self.sym, self.mem
        dst = 0x80104000
        m.write_bytes(self.call(s["GuideHalfGlyph"], 0x824F, 2), b"\x81\x3c")
        m.write_bytes(dst, b"\x55" * 16)
        self.call(s["GuideExpandHalfGlyph"], 0x824F, dst, 0, 7, 2, 2)
        self.assertEqual(struct.unpack("<4I", m.read_bytes(dst, 16)),
                         (0x72222227, 0x22777722, 0x22222222, 0x55555555))

    def test_text_drawn_by_character(self):
        s, m = self.sym, self.mem
        text = 0x80104000
        uploads = self.capture_uploads()
        # Wide, wide from row 0x87, a narrow two-byte one, a narrow one, a space, a skipped CR and a new line.
        m.write_bytes(text, b"\x82\xa0\x87\x5d@\x82\x4fA_ \r\nB\0")
        self.call(s["GuideDrawCharacters"], 320, 16, 7, 2, 14, text)
        self.assertEqual([r for r, _ in uploads],
                         [(320, 16, 4, 15), (324, 16, 4, 15), (328, 16, 2, 15), (330, 16, 2, 15),
                          # The second half of the space goes over the first: the rectangle is not moved.
                          (332, 16, 2, 15), (332, 16, 2, 15), (320, 31, 2, 15)])
        for _, rows in uploads:
            self.assertEqual(set(rows[14]), {0x22222222})
        self.assertEqual({w for row in uploads[4][1] for w in row}, {0x22222222})
        uploads.clear()
        m.write_bytes(text, b"\0")
        self.call(s["GuideDrawCharacters"], 320, 16, 7, 2, 14, text)
        self.assertEqual(uploads, [])

    def test_text_drawn_by_line(self):
        s, m = self.sym, self.mem
        text = 0x80104000
        uploads = self.capture_uploads()

        def draw(data, space_x=1, space_y=2):
            uploads.clear()
            m.write_bytes(text, data + b"\0")
            self.call(s["GuideDrawText"], 320, 16, 7, 2, 14, 14, space_x, space_y, text)
            return [r for r, _ in uploads]

        # A wide character takes 14 + 1 pixels and a narrow one 7 + 1. Lines are rounded up to eight pixels.
        for data, pixels in ((b"A", 8), (b"@A", 8), (b"@\x82\x4f", 8), (b"\x82\xa0", 15), (b"\x87\x5d", 15),
                             (b"_ ", 16), (b"\x82\xa0A\r", 23), (b"\x82\xa0\x82\xa0A", 38)):
            with self.subTest(data=data):
                self.assertEqual(draw(data), [(320, 16, (pixels + 7) // 8 * 2, 16)])
                self.assertEqual(m.read32(s["g_LineWidth"]), pixels)
                for row in uploads[0][1][14:]:
                    self.assertEqual(set(row), {0})
        # The next line starts clean, and a text that ends with a new line adds nothing after it.
        self.assertEqual(draw(b"\x82\xa0\nA"), [(320, 16, 4, 16), (320, 32, 2, 16)])
        second = uploads[1][1]
        draw(b"A")
        self.assertEqual(second, uploads[0][1])
        self.assertEqual(draw(b"A\n"), [(320, 16, 2, 16)])
        self.assertEqual(draw(b""), [])

    def test_draw_text_result_depends_on_the_final_line(self):
        s, m = self.sym, self.mem
        self.stub_calls("LoadImage", "GuideBlitHalfGlyph")
        self.services[s["DrawSync"]] = lambda *_: 7
        text = 0x80104000
        # A newline uploads the preceding line, but its sync result is discarded.
        for data, result in ((b"", 0), (b"A", 7), (b"A\n", 0), (b"A\nB", 7)):
            m.write_bytes(text, data + b"\0")
            self.assertEqual(self.call(s["GuideDrawText"], 320, 16, 7, 2, 14, 14, 1, 2, text), result)

    def test_text_grid_wraps_and_stores_characters(self):
        s, m = self.sym, self.mem
        grid, invoke = self.setup_text_grid()
        cells, text = 0x80105000, 0x80106000
        uploads = self.capture_uploads()
        self.services[s["ClearImage"]] = lambda *_: 0
        invoke(0x1C, "SetGridBuffers", 0x34, cells)
        invoke(0x14, "SetGridTexture", 320, 80, 512, 16)
        invoke(0x48, "SetGridColors", 7, 3)
        m.write16(grid + 46, 3)
        m.write16(grid + 48, 2)
        uploads.clear()

        def put(data):
            m.write_bytes(text, data + b"\0\0\0")
            wraps = self.call(s["GuideGridNeedsWrap"], grid, text)
            result = self.call(s["GuidePutGridCharacter"], grid, text)
            return wraps, result, m.read16(grid + 32), m.read16(grid + 34)

        invoke(0x4C, "SetGridStyle", 0x10)
        none = 0xFFFFFFFF
        self.assertEqual(put(b"AB"), (0, none, 1, 0))
        self.assertEqual(put(b"\x82\xa0"), (0, none, 3, 0))
        # Two cells do not fit in the last column. One does.
        self.assertEqual(put(b"_ "), (0, none, 2, 1))
        self.assertEqual(put(b"\n"), (0, none, 0, 2))
        self.assertEqual(put(b"@AB"), (0, none, 1, 2))
        # @ always takes the two bytes after it, so B is drawn beside A. The next character goes over it.
        self.assertEqual([r for r, _ in uploads],
                         [(320, 80, 2, 14), (322, 80, 4, 14), (320, 94, 4, 14), (320, 108, 4, 14)])
        # Ink 7 on paper 3, above the empty rows between the lines
        self.assertEqual({digit for row in uploads[0][1] for word in row for digit in f"{word:08x}"}, {"0", "3", "7"})
        self.assertEqual(m.read_bytes(cells, 12), b"A\x82\xa0\0_ \0\0@\0\0\0")
        self.assertEqual(m.read_bytes(cells + 12, 3), b"\x10\x10\x10")
        self.assertEqual(m.read_bytes(cells + 24, 1), bytes([2 * 14 + 3]))
        # The first cell with style bit 16 is returned when it is written over.
        m.write16(grid + 32, 0)
        m.write16(grid + 34, 0)
        invoke(0x4C, "SetGridStyle", 0)
        m.write_bytes(cells + 12, b"\0")
        self.assertEqual(put(b"\x82\xa0"), (0, 1, 2, 0))
        # On the last row the buffer scrolls and its first row is used again.
        m.write16(grid + 32, 4)
        m.write16(grid + 34, 2)
        uploads.clear()
        self.assertEqual(put(b"C"), (1, none, 1, 2))
        self.assertEqual(m.read16(grid + 28), 1)
        self.assertEqual([r for r, _ in uploads], [(320, 80, 2, 14)])

    def capture_sprites(self):
        m = self.mem
        sprites = []

        def sort(sprite, table, depth, *_):
            fields = struct.unpack("<IhhHHHBBhhBBB", m.read_bytes(sprite, 23))
            sprites.append(dict(zip(("attribute", "x", "y", "w", "h", "tpage", "u", "v", "cx", "cy", "r", "g", "b"),
                                    fields), table=table, depth=depth))
            return 0

        self.services[self.sym["GsSortFastSprite"]] = sort
        m.write32(self.sym["g_Width"], 640)
        return sprites

    def test_text_grid_drawn_in_two_parts(self):
        s, m = self.sym, self.mem
        grid, invoke = self.setup_text_grid()
        sprites = self.capture_sprites()
        cell = m.read16(0x80075748 + 2)
        for offset, value in ((12, 40), (14, 60), (16, 400), (18, 256 + 8), (20, 512), (22, 16), (24, 40), (26, 4),
                              (82, 9)):
            m.write16(grid + offset, value)

        def draw(top, scroll_y, count):
            sprites.clear()
            m.write16(grid + 28, top)
            m.write16(grid + 74, scroll_y)
            m.write16(grid + 80, count)
            self.call(s["GuideDrawTextGrid"], grid)
            return [(p["x"], p["y"], p["w"], p["h"], p["tpage"], p["u"], p["v"]) for p in sprites]

        page, u = 400 // 64 + 16, 400 % 64 * 4
        # 320 pixels need two sprites, and the second starts at the next texture page.
        self.assertEqual(draw(0, 0, 0), [(-280, -60, 256, 3 * cell, page, u, 8), (-24, -60, 64, 3 * cell, page + 1, 0, 8)])
        self.assertEqual({(p["cx"], p["cy"], p["r"], p["g"], p["b"], p["depth"]) for p in sprites},
                         {(512, 16, 128, 128, 128, 9)})
        # Rows 3, 0 and 1 of the buffer: the last one is hidden until a scroll begins.
        self.assertEqual(draw(3, 0, 0)[::2], [(-280, -60, 256, cell, page, u, 8 + 3 * cell),
                                              (-280, -60 + cell, 256, 2 * cell, page, u, 8)])
        self.assertEqual(draw(3, 5, 1)[::2], [(-280, -60, 256, cell - 5, page, u, 8 + 3 * cell + 5),
                                              (-280, -65 + cell, 256, 3 * cell + 5, page, u, 8)])
        self.assertEqual(draw(0, 5, 1)[::2], [(-280, -60, 256, 4 * cell - 5, page, u, 13),
                                              (-280, -65 + 4 * cell, 256, 5, page, u, 8 + 4 * cell & 0xFF)])

    def test_text_grid_label_and_unknown_area(self):
        s, m = self.sym, self.mem
        grid, _ = self.setup_text_grid()
        sprites = self.capture_sprites()
        text, ops = 0x80106000, 0x80075748
        width, height = m.read16(ops), m.read16(ops + 2)
        drawn = []
        self.assertEqual(m.read32(ops + 0x24), s["GuidePrintGridText"])
        self.services[s["GuideDrawText"]] = lambda *a: drawn.append(a[:4]) or 0
        m.write_bytes(text, b"A" * 40 + b"\nB\0")
        for offset, value in ((0, 384), (2, 256), (4, 400), (6, 300), (8, 512), (10, 17), (74, 0)):
            m.write16(grid + offset, value)
        for chosen, light in ((1, 128), (0, 64), (2, 64)):
            sprites.clear()
            pen = m.read16(grid + 6)
            self.call(s["GuidePrintGridText"], grid, text, 100, 50, chosen)
            self.assertEqual(drawn.pop(), (400, pen, 1, 0))
            self.assertEqual(m.read16(grid + 6), pen + 2 * height)
            self.assertEqual([(p["x"], p["y"], p["w"], p["h"], p["tpage"], p["u"], p["v"]) for p in sprites],
                             [(-220, -70, 256, 2 * height, 22, 64, pen % 256),
                              (36, -70, 40 * width - 256, 2 * height, 23, 0, pen % 256)])
            self.assertEqual({(p["cx"], p["cy"], p["r"], p["g"], p["b"], p["depth"]) for p in sprites},
                             {(512, 17, light, light, light, 0)})
        owner, area = 0x80107000, 0x80107100
        m.write32(owner + 28, area)
        self.call(s["GuideSetUnknownArea"], owner, 10, 20, 3, 4)
        self.assertEqual(struct.unpack("<4h", m.read_bytes(area, 8)), (13, 24, 10, 20))

    def test_window_script_arguments(self):
        s, m = self.sym, self.mem
        menus = (("ItemKinds", "ItemKind", 5), ("Pager", "PagerSelection", 3), ("MonsterMenu", "MenuSelection", 3),
                 ("Rides", "Ride", 10), ("Galleries", "GallerySet", 9))
        for name, variable, count in menus:
            with self.subTest(name=name):
                menu = self.call(s[f"Guide{name}Choices"], 0)
                self.assertEqual(self.call(s[f"Guide{name}Count"], 0), count)
                # Every line of the menu on the disc has a label.
                for i in range(count):
                    self.assertNotEqual(m.read8(m.read32(menu + 32 * i)), 0)
                for value in (0, 2, 0xFFFF):
                    m.write16(s[f"g_{variable}"], value)
                    self.assertEqual(self.call(s[f"Guide{name}Selection"], 0), value | (value >> 15) * 0xFFFF0000)
                self.assertEqual([self.call(s[f"Guide{name}{part}"], 0) for part in ("Vertical", "Confirm", "Cancel")],
                                 [1, 0, 0x40])
        m.write32(s["g_WindowTextPtr"], 0x80104000)
        texts = (("MapName", s["g_RideText"]), ("WindowText", 0x80104000), ("MonsterText", s["g_MonsterTextBuf"]),
                 ("MonsterPageNumber", s["g_MonsterPageNumber"]))
        for name, address in texts:
            self.assertEqual([self.call(s[f"Guide{name}{part}"], 0) for part in ("Text", "Column", "Row")],
                             [address, 0, 0])
        for name in [n for n, *_ in menus] + [n for n, _ in texts]:
            self.assertEqual([self.call(s[f"Guide{name}{part}"], 0) for part in ("Loop", "Timeout", "Pressed", "Held")],
                             [1, 1, 0, 0])

    def test_background_cells(self):
        s, m = self.sym, self.mem
        self.use_display()
        bg, map_, cells, index, table, tags, packet = (0x80100000 + 0x100 * i for i in range(7))
        m.write_bytes(table, struct.pack("<iIIII", 4, tags, 2, 0, 0))
        m.write16(s["g_DrawOffsetX"], 100)
        m.write16(s["g_DrawOffsetY"], 50)
        # Three columns and two rows of 16x8 texels. The cell in the middle of the first row is missing.
        m.write_bytes(map_, struct.pack("<2B2H2x2I", 16, 8, 3, 2, cells, index))
        m.write_bytes(index, struct.pack("<6H", 0, 0xFFFF, 1, 2, 3, 4))
        for i in range(5):
            m.write_bytes(cells + 8 * i, struct.pack("<2B3H", 16 * i, 32, 0x7800 + i, 0, 0xFFE0 + i))

        def draw(width, height, scroll_x, scroll_y, attribute=0):
            m.write_bytes(bg, struct.pack("<I6h3BxI4hi", attribute, 10, 20, width, height, scroll_x, scroll_y, 1, 2, 3,
                                          map_, 4, 5, 4096, 4096, 0))
            m.write32(tags + 28, 0x00ABCDEF)  # depth 5 and the offset 2
            m.write_bytes(packet, bytes(0x100))
            m.write32(s["g_PacketCursor"], packet)
            self.call(s["GsSortBg"], bg, table, 5)
            found, address, end = [], packet, m.read32(s["g_PacketCursor"])
            self.assertTrue(packet <= end <= packet + 0x100)
            while address < end:
                size = m.read8(address + 3)
                following = address + 4 + size * 4
                self.assertLessEqual(following, end)
                found.append((size, m.read_bytes(address + 4, size * 4)))
                # The packets are linked in the order of the screen, and the last one with the old entry.
                self.assertEqual(m.read32(address) & 0xFFFFFF, (following if following != end else 0xABCDEF) & 0xFFFFFF)
                address = following
            self.assertEqual(m.read32(tags + 28), packet & 0xFFFFFF if found else 0x00ABCDEF)
            return found

        def box(x, y, cell, u, v, w, h, mode=0xE1000200, code=0x64):
            return 5, struct.pack("<2I2h2B3H", mode | cell, code << 24 | 0x030201, x, y, 16 * cell + u, 32 + v,
                                  0x7800 + cell, w, h)

        self.assertEqual(draw(48, 16, 0, 0, attribute=0x80000000), [])
        self.assertEqual(m.read_bytes(packet, 0x100), bytes(0x100))
        # A zero in either byte of the cell dimensions encodes 256 texels.
        m.write16(map_, 0)
        self.assertEqual(draw(256, 256, 0, 0), [box(106, 65, 0, 0, 0, 256, 256)])
        m.write_bytes(map_, bytes([16, 8]))
        # Both rows, and a third one that repeats the first
        self.assertEqual(draw(48, 20, 0, 0),
                         [box(106, 65, 0, 0, 0, 16, 8), box(138, 65, 1, 0, 0, 16, 8), box(106, 73, 2, 0, 0, 16, 8),
                          box(122, 73, 3, 0, 0, 16, 8), box(138, 73, 4, 0, 0, 16, 8), box(106, 81, 0, 0, 0, 16, 4),
                          box(138, 81, 1, 0, 0, 16, 4)])
        # The scroll wraps to the left and to the top. Bits 24, 28 and 30 choose the blending, bit 6 raw texels.
        expected = [box(106, 65, 4, 12, 5, 4, 3, 0xE10002A0, 0x67), box(110, 65, 2, 0, 5, 16, 3, 0xE10002A0, 0x67)]
        self.assertEqual(draw(20, 3, -4, -3, attribute=0x51000040), expected)
        # An odd scroll draws one column of texels as a polygon.
        polygon, rest, last = draw(20, 8, 3, 8)
        self.assertEqual(polygon[0], 9)
        self.assertEqual(struct.unpack("<I2h2BH2h2BH2h2BH2h2BH", polygon[1]),
                         (0x2C030201, 106, 65, 35, 32, 0x7802, 107, 65, 35, 32, 2, 106, 73, 35, 40, 0, 107, 73, 35, 40, 0))
        self.assertEqual([rest, last], [box(107, 65, 2, 4, 0, 12, 8), box(119, 65, 3, 0, 0, 7, 8)])
        # The offset is added to the depth here, while GuideLinkPacket subtracts it. A negative sum is only reported.
        self.assertEqual(self.names("printf"), [])
        m.write32(table + 8, 0xFFFFFFF0)
        self.call(s["GsSortBg"], bg, table, 5)
        self.assertEqual(self.names("printf"), ["printf"])

    def use_drive(self, answers):
        """Put a drive behind its four registers. A command gets the next list of (interrupt, bytes)."""
        m, sent = self.mem, []
        read, write = m.read8, m.write8
        state = {"index": 0, "params": [], "pending": [], "response": []}

        def interrupt():
            return state["pending"][0][0] if state["pending"] else 0

        def arrive(items):
            state["pending"] += items
            if state["pending"] and not state["response"]:
                state["response"] = list(state["pending"][0][1])

        def read8(address):
            if address == 0x1F801800:
                return state["index"] | (0x20 if state["response"] else 0)
            if address == 0x1F801801:
                return state["response"].pop(0)
            if address == 0x1F801803:
                return 0xE0 | interrupt()
            return read(address)

        def write8(address, value):
            index = state["index"]
            if address == 0x1F801800:
                state["index"] = value & 3
            elif address == 0x1F801801 and index == 0:
                sent.append((value, *state["params"]))
                state["params"] = []
                arrive(answers.pop(0))
            elif address == 0x1F801802 and index == 0:
                state["params"].append(value)
            elif address == 0x1F801803 and index == 1 and value == 7:
                state["pending"].pop(0)
                state["response"] = []
                arrive([])
            elif not 0x1F801800 <= address < 0x1F801804:
                write(address, value)

        m.read8, m.write8 = read8, write8
        self.stub_calls("puts", "printf")
        self.services[self.sym["VSync"]] = lambda *_: 0
        self.services[self.sym["CheckCallback"]] = lambda *_: 1
        return sent, arrive

    def test_drive_commands_and_answers(self):
        s, m = self.sym, self.mem
        param, result = 0x80100000, 0x80100010
        answers = [[(3, b"\x02")], [(3, b"\x02")], [(3, b"\x02"), (2, b"\x02\x20")], [(5, b"\x11\x40")], [(3, b"\x10")]]
        sent, arrive = self.use_drive(answers)
        m.write_bytes(param, b"\x12\x34\x56\x01")

        def command(code, wait=True):
            m.write_bytes(result, b"\x55" * 8)
            value = self.call(s["CD_cw"], code, param, result, not wait)
            return value, m.read_bytes(result, 8)

        self.call(s["CD_flush"])
        # CdlSetloc sends three of its bytes and keeps four.
        self.assertEqual(command(2), (0, b"\x02" + bytes(7)))
        self.assertEqual(sent[-1], (2, 0x12, 0x34, 0x56))
        self.assertEqual(m.read_bytes(s["CD_pos"], 4), b"\x12\x34\x56\x01")
        # The mode is kept before the drive answers.
        self.assertEqual(command(14, wait=False), (0, b"\x55" * 8))
        self.assertEqual((sent[-1], m.read8(s["CD_mode"])), ((14, 0x12), 0x12))
        self.assertEqual(self.call(s["CD_sync"], 0, result), 2)
        # CdlPause first acknowledges and completes with a second interrupt.
        self.assertEqual(command(9)[0], 0)
        self.assertEqual(self.call(s["CD_sync"], 0, result), 2)
        self.assertEqual(m.read32(s["CD_status1"]), 0x20)
        # An error of the drive, and the shell that was opened. Nothing is printed without CD_debug.
        self.assertEqual(command(1), (0xFFFFFFFF, b"\x11\x40" + bytes(6)))
        self.assertEqual(m.read32(s["CD_nopen"]), 1)
        self.assertEqual(command(1)[0], 0xFFFFFFFF)
        self.assertEqual(m.read32(s["CD_nopen"]), 1)
        self.assertEqual(self.names("puts", "printf"), [])
        # A command without its parameters is not sent.
        count = len(sent)
        self.assertEqual(self.call(s["CD_cw"], 2, 0, 0, 0), 0xFFFFFFFE)
        self.assertEqual(len(sent), count)

    def test_drive_failed_setmode_keeps_requested_mode(self):
        s, m = self.sym, self.mem
        param, result = 0x80100000, 0x80100010
        sent, _ = self.use_drive([[(5, b"\x01\x40")]])
        self.call(s["CD_flush"])
        m.write32(s["CD_debug"], 1)
        m.write8(s["CD_mode"], 0)
        m.write8(param, 0x80)
        self.assertEqual(self.call(s["CD_cw"], 14, param, result, 0), 0xFFFFFFFF)
        self.assertEqual(sent, [(14, 0x80)])
        self.assertEqual(m.read_bytes(result, 8), b"\x01\x40" + bytes(6))
        self.assertEqual(m.read8(s["CD_mode"]), 0x80)
        self.assertEqual(self.names("puts", "printf"), ["printf", "printf"])

    def test_drive_data_interrupts(self):
        s, m = self.sym, self.mem
        result = 0x80100010
        sent, arrive = self.use_drive([])
        ready, sync = 0x801F8000, 0x801F8010
        self.services[ready] = lambda kind, data, *_: self.calls.append(("ready", kind, m.read_bytes(data, 2))) or 0
        self.services[sync] = lambda kind, data, *_: self.calls.append(("sync", kind, m.read_bytes(data, 2))) or 0
        m.write32(s["CD_cbready"], ready)
        m.write32(s["CD_cbsync"], sync)
        for interrupt, data, calls, kind in ((1, b"\x22", [("ready", 1)], 1), (4, b"\x02", [("ready", 4)], 4),
                                             (1, b"\x01", [("ready", 1)], 1), (1, b"\x01\x80", [("ready", 5)], 5),
                                             (5, b"\x05\x80", [("ready", 5), ("sync", 5)], 5)):
            with self.subTest(interrupt=interrupt, data=data):
                self.calls.clear()
                arrive([(interrupt, data)])
                self.assertEqual(self.call(s["CD_ready"], 0, result), kind)
                self.assertEqual([c[:2] for c in self.calls], calls)
                self.assertEqual(m.read_bytes(result, 8), data.ljust(8, b"\0"))
        # An unknown interrupt is dropped, and the newer library does not take it for an answer.
        self.calls.clear()
        arrive([(6, b"\0")])
        self.assertEqual(self.call(s["CD_ready"], 1, result), 0)
        self.assertEqual([c[0] for c in self.calls], ["puts", "printf"])

    def test_strtok(self):
        s, m = self.sym, self.mem
        text, delimiters = 0x80100000, 0x80100100

        def words(string, separators):
            m.write_bytes(text, string + b"\0")
            m.write_bytes(delimiters, separators + b"\0")
            found, word = [], self.call(s["strtok"], text, delimiters)
            while word:
                self.assertTrue(text <= word < text + len(string))
                if found:
                    self.assertGreater(word - text, found[-1][0])
                data = m.read_bytes(word, text + len(string) + 1 - word)
                found.append((word - text, data[:data.index(0)]))
                word = self.call(s["strtok"], 0, delimiters)
            return found

        self.assertEqual(words(b",,ab, c\xe9,", b", "), [(2, b"ab"), (6, b"c\xe9")])
        self.assertEqual(words(b"a\xe9b", b"\xe9"), [(0, b"a"), (2, b"b")])
        self.assertEqual(words(b"ab c", b""), [(0, b"ab c")])
        self.assertEqual(words(b" , ", b", "), [])
        self.assertEqual(words(b"", b","), [])
        self.assertEqual(self.call(s["strtok"], 0, delimiters), 0)

    def use_font(self):
        s, m = self.sym, self.mem
        for name in ("FntLoad", "FntOpen", "FntFlush", "FntPrint", "SetDumpFnt"):
            self.services.pop(s[name], None)

        def fill(start, value, count, *_):
            m.write_bytes(start, bytes([value]) * count)
            return start

        def length(string, *_):
            count = 0
            while m.read8(string + count):
                count += 1
            return count

        self.services[s["memset"]] = fill
        self.services[s["strlen"]] = length
        self.stub_calls("LoadImage", "DrawOTag")
        self.call(s["FntLoad"], 960, 256)

    def test_debug_font_text(self):
        s, m = self.sym, self.mem
        self.use_font()
        text = 0x80100000
        self.assertEqual(self.names("LoadImage"), ["LoadImage"] * 2)
        self.assertEqual(self.call(s["FntOpen"], 16, 24, 64, 24, 0, 30), 0)
        self.assertEqual(self.call(s["FntOpen"], 0, 0, 0, 0, 2, 2000), 1)
        streams = s["g_FontStreams"]
        # The second stream gets the characters that are left.
        self.assertEqual([m.read32(streams + 48 * i + 28) for i in range(2)], [30, 994])

        def show(stream, string, *args):
            m.write_bytes(text, string + b"\0")
            m.write32(streams + 48 * stream + 40, 0)
            count = self.call(s["FntPrint"], stream, text, *args)
            data = m.read32(streams + 48 * stream + 36)
            return m.read_bytes(data, count) if count < 0x80000000 else None

        self.assertEqual(show(1, b"%d|%5d|%d%%", 0, 0xFFFFFFF4, 1234567), b"0|  -12|1234567%")
        self.assertEqual(show(1, b"%x|%04X|%4X|%c", 0, 0x1AB, 0xF0, 65), b"0|01AB|  F0|A")
        m.write_bytes(text + 64, b"word\0")
        self.assertEqual(show(1, b"%6s|%2s", text + 64, text + 64), b"  word|word")
        self.assertEqual(show(0, b"A" * 30), b"A" * 30)
        self.assertIsNone(show(0, b"A" * 31))
        # Without the number of a stream the text goes to the chosen one, behind what it holds.
        self.call(s["SetDumpFnt"], 1)
        self.assertEqual(m.read32(s["GPU_printf"]), s["FntPrint"])
        m.write32(streams + 48 + 40, 0)
        m.write_bytes(text, b"n=%d\0")
        self.assertEqual(self.call(s["FntPrint"], text, 7), 3)
        self.assertEqual(self.call(s["FntPrint"], text, 8), 6)
        self.assertEqual(m.read_bytes(m.read32(streams + 48 + 36), 7), b"n=7n=8\0")
        self.call(s["SetDumpFnt"], 3)
        self.assertEqual(m.read32(s["g_FontDumpStream"]), 1)
        for stream in range(2, 8):
            self.assertEqual(self.call(s["FntOpen"], 0, 0, 0, 0, 0, 1), stream)
        self.assertEqual(self.call(s["FntOpen"], 0, 0, 0, 0, 0, 1), 0xFFFFFFFF)

    def test_debug_font_stream_boundaries(self):
        s, m = self.sym, self.mem
        self.use_font()
        text = 0x80100000
        self.call(s["FntOpen"], 0, 0, 32, 16, 0, 3)
        # SetDumpFnt accepts the next slot even before it has a text buffer.
        self.call(s["SetDumpFnt"], 1)
        self.assertEqual(m.read32(s["g_FontDumpStream"]), 1)
        m.write_bytes(text, b"next\0")
        self.assertEqual(self.call(s["FntPrint"], text), 0xFFFFFFFF)
        self.assertEqual(self.call(s["FntOpen"], 0, 0, 32, 16, 0, 8), 1)
        self.assertEqual(self.call(s["FntPrint"], text), 4)
        # The terminator at capacity, then the first excess byte, reach the adjacent stream.
        m.write_bytes(text, b"ABC\0")
        self.assertEqual(self.call(s["FntPrint"], 0, text), 3)
        self.assertEqual(m.read_bytes(s["g_FontText"], 8), b"ABC\0ext\0")
        m.write_bytes(text, b"DE\0")
        self.assertEqual(self.call(s["FntPrint"], 0, text), 0xFFFFFFFF)
        self.assertEqual(m.read_bytes(s["g_FontText"], 8), b"ABCDext\0")

    def test_debug_font_packets(self):
        s, m = self.sym, self.mem
        self.use_font()
        text, streams = 0x80100000, s["g_FontStreams"]
        self.call(s["FntOpen"], 16, 24, 32, 16, 0, 40)
        self.call(s["FntOpen"], 16, 24, 0, 40, 1, 40)

        def flush(stream, string):
            m.write_bytes(text, string + b"\0")
            self.call(s["FntPrint"], stream, text)
            sprites = m.read32(streams + 48 * stream + 32)
            for i in range(40):
                m.write16(sprites + 16 * i + 8, 0xFFFF)
            packets = self.call(s["FntFlush"], stream)
            self.assertEqual(packets, streams + 48 * stream + 16)
            self.assertEqual(self.calls.pop()[1][0], packets)
            self.assertEqual(m.read8(m.read32(streams + 48 * stream + 36)), 0)
            found = []
            for i in range(40):
                r, g, b, _, x, y, u, v = struct.unpack("<4B2h2B", m.read_bytes(sprites + 16 * i + 4, 10))
                if x != -1:
                    found.append((x, y, u, v, r, g, b))
            return found

        gray = (128, 128, 128)
        # Lower case uses the capitals. The fifth column is outside, and so is the third line.
        self.assertEqual(flush(0, b"a B0Z\nC\nD"),
                         [(16, 24, 8, 16, *gray), (32, 24, 16, 16, *gray), (40, 24, 0, 8, *gray), (16, 32, 80, 24, *gray)])
        self.assertEqual(flush(0, b"~c190A"), [(16, 24, 8, 16, 16, 144, 0)])
        # A window without a width does not wrap, and the background gets the size of the text.
        self.assertEqual([p[0] for p in flush(1, b"ABCDEF\tG\nH\n")], [16, 24, 32, 40, 48, 56, 96, 16])
        self.assertEqual(struct.unpack("<4h", m.read_bytes(streams + 48 + 8, 8)), (16, 24, 88, 24))


if __name__ == "__main__":
    unittest.main()
