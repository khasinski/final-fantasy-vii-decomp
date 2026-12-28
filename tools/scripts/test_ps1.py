"""Interpreter checks independent of game discs and compiler outputs."""

import random
import struct
import unittest

from verify_nonmatching_equiv import GTE, HALT_PC, PSXMemory, R3000, field_animation


class FieldAnimation(unittest.TestCase):
    def test_tracks_end_before_the_value_tables(self):
        rng = random.Random(7)
        seen = 0
        for bones in range(5):
            header, data = field_animation(rng, bones, 6, 0x80062000)
            animated, fixed, angles = struct.unpack_from("<3H", header, 6)
            self.assertEqual(animated, 4 + 8 * bones)
            self.assertEqual(fixed - animated, 3 * 6 * 2)
            self.assertEqual(angles - fixed, 3 * 2)
            self.assertEqual(len(data) - angles, 3 * 6)
            for i in range(bones):
                flags, *channels = struct.unpack_from("<7B", data, 4 + 8 * i)
                self.assertEqual(flags & ~0x77, 0)
                seen |= flags
                for axis in range(3):
                    if flags & (1 << axis):
                        self.assertLess(channels[axis], 3)
                    if flags & (0x10 << axis):
                        self.assertLess(channels[3 + axis], 3)
                    else:
                        self.assertIn(channels[3 + axis], (0, 1, 2, 0xFF))
        self.assertEqual(seen, 0x77)


class Interpreter(unittest.TestCase):
    def test_device_call_sees_delay_slot_and_resumes_at_return_address(self):
        memory = PSXMemory()
        cpu = R3000(memory, GTE())
        cpu.r[16] = HALT_PC
        memory.write_bytes(0x80010000, struct.pack(
            "<5I",
            0x0C008000,  # jal 0x80020000
            0x24040007,  # addiu a0, zero, 7
            0x24420001,  # addiu v0, v0, 1
            0x02000008,  # jr s0
            0,
        ))
        cpu.run(0x80010000, services={0x80020000: lambda a, *_: -a})
        self.assertEqual(cpu.r[2], 0xFFFFFFFA)

    def test_leading_sign_bits(self):
        gte = GTE()
        for value, count in ((0, 32), (-1, 32), (1, 31), (-2, 31), (0x80000000, 1), (0x40000000, 1)):
            gte.write_dr(30, value)
            gte.write_dr(31, 0)
            self.assertEqual(gte.read_dr(31), count)

    def test_square_saturates_ir_but_preserves_mac(self):
        gte = GTE()
        for i, value in enumerate((-256, 2, -3)):
            gte.write_dr(9 + i, value)
        gte.exec_cmd(0x28)
        self.assertEqual(gte.dr[25:28], [65536, 4, 9])
        self.assertEqual(gte.dr[9:12], [32767, 4, 9])
        self.assertEqual(gte.read_cr(31), 0x81000000)
        gte.write_dr(9, -256)
        gte.exec_cmd(0x28 | (1 << 19))
        self.assertEqual(gte.dr[25:28], [16, 0, 0])
        self.assertEqual(gte.read_cr(31), 0)


if __name__ == "__main__":
    unittest.main()
