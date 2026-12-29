"""Regression cases for classification and the denominators in docs/coverage.md."""

import json
import re
import unittest
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from coverage import assembly_kind, page, target_share
from guide_hasm import verify_hasm, without_addresses
from hasm import HEAD, count_signs, evidence_error
from retail import ROOT


class HandwrittenAssembly(unittest.TestCase):
    def test_evidence_must_match_the_object(self):
        original = Path("src/PREVIEWS/main/memcopy.s").read_text()
        with TemporaryDirectory() as folder:
            for name, text, expected in (
                ("original", original, "hasm"),
                ("missing", original.replace(HEAD, ""), "asm"),
                ("stale", original.replace("SysMemCopy  load", "SysMemCopy  stale load"), "asm"),
                ("extra", original.replace(HEAD, HEAD + "\n#   extra"), "asm"),
            ):
                with self.subTest(name=name):
                    path = Path(folder) / (name + ".s")
                    path.write_text(text)
                    self.assertEqual(assembly_kind(str(path)), expected)

    def test_marker_alone_cannot_promote_a_function(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "plain.s"
            text = f"""{HEAD}
.include "macro.inc"
.set noreorder
.text
glabel Plain
    jr $ra
     nop
endlabel Plain
"""
            path.write_text(text)
            self.assertIn("no sign", evidence_error(str(path), folder, write=True))
            self.assertEqual(path.read_text(), text)

    def test_unconditional_branch(self):
        self.assertEqual(count_signs([0x04010000], {}, 0)["b_zero"], 1)  # bgez $zero
        self.assertEqual(count_signs([0x04000000], {}, 0)["b_zero"], 0)  # bltz $zero

    def test_angle_branch_requires_the_same_register_and_fallthrough(self):
        # negu t0,t0 / bgez t0,PC+8 / andi t0,t0,0xfff
        negate, branch, mask = 0x00084023, 0x05010001, 0x31080FFF

        def count(words):
            return count_signs(words, {}, 0)["angle_fallthrough"]

        self.assertEqual(count([negate, branch, mask, 0]), 1)
        self.assertEqual(count([negate, branch, mask]), 0)  # no target in this procedure
        # bltz, a different source register, or a target beyond the fallthrough
        for other in (0x05000001, 0x05210001, 0x05010002):
            self.assertEqual(count([negate, other, mask, 0, 0]), 0)
        self.assertEqual(count([negate, branch, mask - 1, 0]), 0)
        self.assertEqual(count([0x00084823, branch, mask, 0]), 0)  # negu t1,t0

    def test_three_temporaries_with_v1_free(self):
        def found(*words):
            signs = count_signs([*words, 0x03E00008, 0], {}, 0)
            return signs["no_v"], signs["no_v1"]

        t0, t1, t2, v1 = 0x8CA80000, 0x8CA90004, 0x8CAA0008, 0x8CA30000  # lw from $a1
        result = 0x00801021  # move v0,a0
        self.assertEqual(found(t0, t1, t2, result), (0, 1))
        self.assertEqual(found(t0, t1, t2), (1, 0))  # both free
        self.assertEqual(found(t0, t1, result), (0, 0))  # two are not enough
        self.assertEqual(found(t0, t1, t2, v1, result), (0, 0))
        self.assertEqual(found(t0, t1, t2, result, 0x8CA60000), (0, 0))  # uses a2
        self.assertEqual(found(t0, t1, t2, result, 0xAC820000), (0, 0))  # stores v0
        self.assertEqual(found(t0, t1, t2, result, 0x0C004000), (0, 0))  # calls another function
        self.assertEqual(found(t0, t1, t2, 0x00851021), (0, 0))  # adds the arguments

    def test_target_and_overall_shares(self):
        counts = Counter(c=80, exceptions=4, hasm=20)
        report = page({"SAMPLER": counts})
        self.assertIn("C target coverage is 100.00%", report)
        self.assertIn("| 80 | 0 | 100.00% | 20 | 80.00% | 4 | 76.00% |", report)
        counts.update(asm=4, hasm=-4)
        self.assertIn("| 80 | 4 | 95.24% | 16 | 80.00% | 4 | 76.00% |", page({"SAMPLER": counts}))
        self.assertEqual(target_share(999996, 1000000), ">99.99%")


class GuideProcedures(unittest.TestCase):
    BASE = 0x80010000
    STUB = (0x240A00A0, 0x01400008, 0x2409003F)

    def verify(self, symbols=None, ranges=(), caller=0x0C004000, **changes):
        entry = {"start": "0x80010000", "size": 12, "identity": "call", "signs": {"bios": "A0:3f"}} | changes
        image = b"".join(word.to_bytes(4, "little") for word in (*self.STUB, 0, caller, 0))
        names = {"printf": self.BASE} if symbols is None else symbols
        return verify_hasm({"printf": entry}, image, self.BASE, dict(names, main=self.BASE + 16), ranges, {"main": 8})

    def test_an_entry_needs_identity_and_instructions(self):
        self.assertEqual(self.verify(), {"printf": 12})
        for message, changes in (
            ("the disc shows", {"signs": {"bios": "A0:40"}}),
            ("the disc shows", {"signs": {"bios": "A0:3f", "trap": 1}}),
            ("no matched C", {"symbols": {}}),
            ("no matched C", {"caller": 0}),
            ("no matched C", {"caller": 0x0C004001}),
            ("unknown identity", {"identity": ""}),
            ("does not end", {"size": 8}),
            ("outside", {"size": 28}),
            ("outside", {"size": 4}),
            ("overlaps", {"ranges": [(0x80010008, 0x80010010)]}),
            ("is called puts", {"symbols": {"puts": self.BASE}}),
        ):
            with self.subTest(changes=changes), self.assertRaisesRegex(ValueError, message):
                self.verify(**changes)

    def test_demo_must_be_present_to_count(self):
        with patch("guide_hasm.demo_procedure", return_value=None):
            self.assertEqual(self.verify(identity="demo SAMPLER"), {})
        with patch("guide_hasm.demo_procedure", return_value=self.STUB):
            self.assertEqual(self.verify(identity="demo SAMPLER"), {"printf": 12})

    def test_angle_branches_need_repetition_and_a_demo(self):
        angle = [0x00084023, 0x05010001, 0x31080FFF]

        def verify(count, identity):
            words = angle * count + [0x03E00008, 0]
            image = b"".join(word.to_bytes(4, "little") for word in words)
            entry = {"start": hex(self.BASE), "size": len(image), "identity": identity,
                     "signs": {"angle_fallthrough": count}}
            return verify_hasm({"Rotate": entry}, image, self.BASE, {}, [], {})

        with self.assertRaisesRegex(ValueError, "need repetition"):
            verify(1, "demo SAMPLER")
        with self.assertRaisesRegex(ValueError, "demo comparison"):
            verify(3, "call")
        with patch("guide_hasm.demo_procedure", return_value=angle * 3 + [0x03E00008, 0]):
            self.assertEqual(verify(3, "demo SAMPLER"), {"Rotate": 44})
        with patch("guide_hasm.demo_procedure", return_value=angle * 3 + [0x03E00008, 1]):
            with self.assertRaisesRegex(ValueError, "differs from"):
                verify(3, "demo SAMPLER")

    def test_register_evidence_alone_needs_an_exact_named_demo_match(self):
        words = [0x8CA80000, 0x8CA90004, 0x8CAA0008, 0x00801021, 0x03E00008, 0]
        image = b"".join(w.to_bytes(4, "little") for w in words)

        def verify(identity):
            entry = {"start": hex(self.BASE), "size": len(image), "identity": identity, "signs": {"no_v1": 1}}
            return verify_hasm({"Copy": entry}, image, self.BASE, {}, [], {})

        with patch("guide_hasm.demo_procedure", return_value=words):
            self.assertEqual(verify("demo SAMPLER"), {"Copy": 24})
            for identity in ("call", "demo SAMPLER:Other"):
                with self.assertRaisesRegex(ValueError, "same-name"):
                    verify(identity)
        with patch("guide_hasm.demo_procedure", return_value=[words[0] + 4, *words[1:]]):
            with self.assertRaisesRegex(ValueError, "exact match"):
                verify("demo SAMPLER")
        with patch("guide_hasm.demo_procedure", return_value=None):
            self.assertEqual(verify("demo SAMPLER"), {})

    def test_debugger_calls_need_their_number_procedure_and_caller(self):
        move_a2_a1, move_a1_a0, move_a3_a2 = 0x00A03021, 0x00802821, 0x00C03821
        back = [0x03E00008, 0]

        def code(number):
            return number << 6 | 13

        def verify(words, name="GuideHostOpen", number="0x103", identity="call", symbols=None, caller=0x0C004000):
            image = b"".join(word.to_bytes(4, "little") for word in (*words, caller, 0))
            end = len(words) * 4
            entry = {"start": hex(self.BASE), "size": end, "identity": identity, "signs": {"host": number}}
            names = {name: self.BASE} if symbols is None else symbols
            return verify_hasm({name: entry}, image, self.BASE, dict(names, main=self.BASE + end), [], {"main": 8})

        result = [0x10400002, 0x00601021, 0x2402FFFF, *back]  # v1 on success, -1 otherwise
        opened = [move_a2_a1, move_a1_a0, code(0x103), *result]
        self.assertEqual(verify(opened), {"GuideHostOpen": 32})
        self.assertEqual(verify([code(0x101), *back], "GuideInitHost", "0x101"), {"GuideInitHost": 12})
        seek = [move_a3_a2, move_a2_a1, move_a1_a0, code(0x107), *result]
        self.assertEqual(verify(seek, "GuideHostSeek", "0x107"), {"GuideHostSeek": 36})
        read = [code(0x105), *result]
        self.assertEqual(verify(read, "GuideHostRead", "0x105"), {"GuideHostRead": 24})
        close = [move_a1_a0, code(0x104), *back]
        self.assertEqual(verify(close, "GuideHostClose", "0x104"), {"GuideHostClose": 16})
        with self.assertRaisesRegex(ValueError, "the disc shows"):
            verify([move_a1_a0, code(0x104), *result], "GuideHostClose", "0x104")
        for words in (
            [*opened[:3], *back],  # missing result handling
            [*opened[:3], 0x10400001, *result[1:]],  # wrong success target
            [*opened[:4], 0, *result[2:]],  # lost result
            [*opened[:5], 0x24020000, *back],  # zero on error
            [*opened[:-1], move_a1_a0],  # changed return delay slot
            [move_a2_a1, move_a1_a0, code(0x104), *result],  # the number of another call
            [move_a2_a1, move_a1_a0, code(0x108), *result],  # not a file request
            [move_a2_a1, move_a1_a0, 0x103 << 16 | 13, *result],  # the number in the other field
            [move_a2_a1, move_a1_a0, 0x0007000D, *result],  # division by zero in compiled code
            [move_a1_a0, move_a2_a1, code(0x103), *result],  # overwrites an argument before moving it
            [move_a1_a0, code(0x103), *result],
            [move_a2_a1, move_a1_a0, code(0x103), code(0x103), *result],
        ):
            with self.assertRaisesRegex(ValueError, "the disc shows"):
                verify(words)
        with self.assertRaisesRegex(ValueError, "its own procedure"):
            verify(opened, "GuideHostSeek")
        with self.assertRaisesRegex(ValueError, "a call from matched C"):
            verify(opened, identity="demo PREVIEWS")
        with self.assertRaisesRegex(ValueError, "no matched C"):
            verify(opened, caller=0)
        with self.assertRaisesRegex(ValueError, "no matched C"):
            verify(opened, symbols={})
        with self.assertRaisesRegex(ValueError, "is called Other"):
            verify(opened, symbols={"Other": self.BASE})

    def test_gte_setters_stand_where_the_library_has_them(self):
        # Distances from SetIR123 in psyz/decomp/symbols.400.txt. The next symbol starts at +0xac.
        offsets = {"SetIR123": 0, "SetIR0": 0x14, "SetSZfifo3": 0x20, "SetSZfifo4": 0x34, "SetSXSYfifo": 0x4C,
                   "SetRii": 0x60, "SetMAC123": 0x74, "SetData32": 0x88, "SetDQA": 0x94, "SetDQB": 0xA0}
        listed = (ROOT / "configs/PREVIEWS/sym.main.txt").read_text()
        demo = {name: int(address, 16) for name, address in re.findall(r"^(\w+) = (0x\w+);", listed, re.M)}
        entries = json.loads((ROOT / "configs/GUIDE/main.json").read_text())["hasm"]
        guide = {name: int(entry["start"], 16) for name, entry in entries.items()}
        for found in (demo, guide):
            self.assertEqual({name: found[name] - found["SetIR123"] for name in offsets}, offsets)
        ends = list(offsets.values())[1:] + [0xAC]
        for (name, start), end in zip(offsets.items(), ends, strict=True):
            with self.subTest(name=name):
                self.assertEqual(entries[name]["size"], end - start)
        for name in ("SetIR0", "SetData32"):
            self.assertEqual(entries[name]["identity"], "demo PREVIEWS")
            self.assertEqual(entries[name]["signs"], {"gte": 1})

    def test_a_gte_setter_needs_a_name_in_the_demo(self):
        setter = [0x48844000, 0x03E00008, 0]  # mtc2 a0,$8
        image = b"".join(word.to_bytes(4, "little") for word in setter)
        exe = bytearray(0x800) + image
        exe[0x18:0x1C] = self.BASE.to_bytes(4, "little")

        def verify(listed, code=exe):
            entry = {"start": hex(self.BASE), "size": 12, "identity": "demo PREVIEWS", "signs": {"gte": 1}}
            with patch("guide_hasm.demo_files", return_value=(listed, bytes(code))):
                return verify_hasm({"SetIR0": entry}, image, self.BASE, {}, [], {})

        self.assertEqual(verify("SetIR0 = 0x80010000; // type:func"), {"SetIR0": 12})
        # The same instructions without the name, and the name with another register
        with self.assertRaisesRegex(ValueError, "PREVIEWS has no procedure SetIR0"):
            verify("func_80010000 = 0x80010000; // type:func")
        other = exe[:0x800] + (0x4884F000).to_bytes(4, "little") + exe[0x804:]
        with self.assertRaisesRegex(ValueError, "SetIR0 differs from PREVIEWS"):
            verify("SetIR0 = 0x80010000; // type:func", other)

    def test_polygon_slot_checks_both_name_and_address(self):
        base = 0x800BA180
        entry = {"start": hex(base), "size": 12, "identity": "slot 0x800ba190", "signs": {"gte": 1}}
        image = b"".join(word.to_bytes(4, "little") for word in (0x4A000001, 0x03E00008, 0, 0, base, base + 4))
        name = "GsTMDfastF3L"
        self.assertEqual(verify_hasm({name: entry}, image, base, {}, [], {}), {name: 12})
        for wrong in ({"GsTMDfastF3LFG": entry}, {name: entry | {"identity": "slot 0x800ba194"}}):
            with self.assertRaisesRegex(ValueError, "does not point"):
                verify_hasm(wrong, image, base, {}, [], {})

    def test_only_addresses_are_ignored(self):
        lui, load, add = 0x3C028001, 0x8C430010, 0x24840010
        self.assertEqual(without_addresses([lui, load, add]), [0x3C020000, 0x8C430000, add])
        constants = [0x3C021234, 0x34425678]
        self.assertEqual(without_addresses(constants), constants)
        self.assertEqual(without_addresses([lui, 0x8C420010, load])[-1], load)


if __name__ == "__main__":
    unittest.main()
