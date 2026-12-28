"""Small streams that exercise both the stage and the Guide archive reader."""

import unittest

from ff7_lzss import expand, lzs_bytes


class LZSS(unittest.TestCase):
    def test_overlap_trace(self):
        tokens = []
        data = bytes.fromhex("04 00 00 00 01 41 EE F2")
        self.assertEqual(lzs_bytes(data, lambda *t: tokens.append(t)), b"AAAAAA")
        self.assertEqual(tokens, [(0, 1, None, 1), (1, 2, 0, 5)])

    def test_shared_history_and_fresh_flags(self):
        out = bytearray()
        expand(b"\x03AB", out)
        expand(bytes.fromhex("00 EE F1"), out)
        self.assertEqual(out, b"ABABAB")

    def test_zero_fill_and_wraparound(self):
        out = bytearray()
        expand(bytes.fromhex("00 EB F0"), out)
        self.assertEqual(out, bytes(3))
        out = bytearray(b"ABC" + bytes(4093))
        expand(bytes.fromhex("00 EE F0"), out)
        self.assertEqual(out[-3:], b"ABC")

    def test_bad_lengths(self):
        for data in (b"", bytes.fromhex("01 00 00 00"), bytes.fromhex("02 00 00 00 00 EE")):
            with self.assertRaises(ValueError):
                lzs_bytes(data)
