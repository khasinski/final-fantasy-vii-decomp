"""Regression cases for classification and the denominators in docs/coverage.md."""

import unittest
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory

from coverage import assembly_kind, page, target_share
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


if __name__ == "__main__":
    unittest.main()
