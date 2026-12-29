"""Regression cases for classification and the denominators in docs/coverage.md."""

import unittest
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory

from coverage import assembly_kind, page, target_share
from guide_hasm import verify_hasm, without_addresses
from hasm import HEAD, count_signs, evidence_error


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

    def test_target_and_overall_shares(self):
        counts = Counter(c=80, exceptions=4, hasm=20)
        report = page({"SAMPLER": counts})
        self.assertIn("C target coverage is 100.00%", report)
        self.assertIn("| 80 | 0 | 100.00% | 20 | 80.00% | 4 | 76.00% |", report)
        counts.update(asm=4, hasm=-4)
        self.assertIn("| 80 | 4 | 95.24% | 16 | 80.00% | 4 | 76.00% |", page({"SAMPLER": counts}))
        self.assertEqual(target_share(999996, 1000000), ">99.99%")


class GuideProcedures(unittest.TestCase):
    """The checks of the hasm map of the Perfect Guide, on a small image with a BIOS stub and a table entry."""

    BASE = 0x80010000
    WORDS = (0x240A00A0, 0x01400008, 0x2409003F, 0, 0x80010000)

    def verify(self, symbols=None, ranges=(), **changes):
        entry = {"start": "0x80010000", "size": 12, "identity": "slot 0x80010010", "signs": {"bios": "A0:3f"}} | changes
        image = b"".join(word.to_bytes(4, "little") for word in self.WORDS)
        return verify_hasm({"printf": entry}, image, self.BASE, symbols or {}, ranges)

    def test_an_entry_needs_identity_and_instructions(self):
        self.assertEqual(self.verify(), ({"printf": 12}, 1))
        self.assertEqual(self.verify({"printf": 0x80010000}, identity="call"), ({"printf": 12}, 1))
        for message, changes in (
            ("the disc shows", {"signs": {"bios": "A0:40"}}),
            ("the disc shows", {"signs": {"bios": "A0:3f", "trap": 1}}),
            ("does not point", {"identity": "slot 0x8001000c"}),
            ("no matched C", {"identity": "call"}),
            ("unknown identity", {"identity": ""}),
            ("does not end", {"size": 8}),
            ("outside", {"size": 24}),
            ("overlaps", {"ranges": [(0x80010008, 0x80010010)]}),
            ("is called puts", {"symbols": {"puts": 0x80010000}}),
        ):
            with self.subTest(changes=changes), self.assertRaisesRegex(ValueError, message):
                self.verify(**changes)

    def test_only_addresses_are_ignored(self):
        lui, load, add = 0x3C028001, 0x8C430010, 0x24840010
        self.assertEqual(without_addresses([lui, load, add]), [0x3C020000, 0x8C430000, add])


if __name__ == "__main__":
    unittest.main()
