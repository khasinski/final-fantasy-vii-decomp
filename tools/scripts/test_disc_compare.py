"""Small ISO fixtures for multi-disc identification and coverage."""

import io
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import retail

from disc_compare import compare, release


class DiscComparison(unittest.TestCase):
    def test_disc_marker_and_boot(self):
        for boot, name, number in (("SLPS_010.59", "JP_INT", 3), ("SLPS_007.01", "JP", 2),
                                   ("SCES_208.67", "PAL", 3), ("SCUS_941.63", "USA", 2)):
            path = "MINT/DISKNUM.CNF" if name == "JP_INT" else "MINT/DISKINFO.CNF"
            f = io.BytesIO(bytes(24) + f"DISK000{number}".encode() + bytes(2040))
            self.assertEqual(release(f, boot, {path: (0, 8)}), (name, number))

    def test_same_boot_cannot_replace_disc_one(self):
        with TemporaryDirectory() as tmp, patch.object(retail, "ROOT", Path(tmp)):
            folder = Path(tmp, "disc")
            folder.mkdir()
            for n in (1, 2):
                (folder / f"{n}.bin").write_bytes(bytes(24) + f"DISK000{n}".encode() + bytes(2352 * 17))
            entry = "SCUS_941.63", {"MINT/DISKINFO.CNF": (0, 8)}
            with patch.object(retail, "read_directory", return_value=entry):
                self.assertEqual(retail.scan(), {"USA": [folder / "1.bin"]})
                with patch.object(retail, "pick", return_value=folder / "2.bin"):
                    with self.assertRaisesRegex(ValueError, "expected Disc 1"):
                        retail.extract("USA")

    def test_wrong_disc(self):
        with self.assertRaises(ValueError):
            release(io.BytesIO(bytes(24) + b"DISK0002" + bytes(2040)), "SLPS_010.59", {"MINT/DISKNUM.CNF": (0, 8)})

    def test_extras_are_separate_from_common_code(self):
        a = dict(entries={"@boot": (1, 4), "MOVIE/A": (2, 4)}, files={"@boot": "a"}, modules={"main": "a"})
        b = dict(boot="other", entries={"@boot": (1, 4), "SNOVA/B": (2, 5), "MOVIE/C": (3, 5)},
                 files={"@boot": "a", "SNOVA/B": "b"}, modules={"main": "a"})
        diff = compare(a, b)
        self.assertEqual(diff["different_modules"], [])
        self.assertEqual(diff["added"], {"SNOVA/B": (2, 5)})
        self.assertEqual(diff["movie_removed"], ["MOVIE/A"])
        b["modules"]["main"] = "new"
        self.assertEqual(compare(a, b)["different_modules"], ["main"])
