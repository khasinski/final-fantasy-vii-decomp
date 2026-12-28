"""Interpreter checks independent of game discs and compiler outputs."""

import struct
import unittest

from verify_nonmatching_equiv import GTE, HALT_PC, PSXMemory, R3000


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
