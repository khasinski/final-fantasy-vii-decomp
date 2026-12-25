#!/usr/bin/env python3
"""R3000 + PS1 GTE (psx-spx) interpreter and random-input equivalence verifier
for handwritten assembly (.s) vs C equivalents in nonmatching/.

Usage:
    python3 tools/scripts/verify_nonmatching_equiv.py [--trials 3000]
"""
import argparse
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HALT_PC = 0x80000004


def s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def u32(v):
    return v & 0xFFFFFFFF


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def s8(v):
    v &= 0xFF
    return v - 0x100 if v & 0x80 else v


def clamp(v, lo, hi):
    if v < lo:
        return lo
    if v > hi:
        return hi
    return v


class PSXMemory:
    """Minimal PS1 memory: 2 MB RAM (0x80000000 / 0x00000000) + 1 KB scratchpad (0x1F800000)."""

    def __init__(self):
        self.ram = bytearray(0x200000)
        self.scratch = bytearray(0x400)

    def _loc(self, addr):
        addr &= 0xFFFFFFFF
        if 0x1F800000 <= addr < 0x1F800400:
            return self.scratch, addr - 0x1F800000
        off = addr & 0x001FFFFF
        return self.ram, off

    def read8(self, addr):
        buf, off = self._loc(addr)
        return buf[off]

    def read16(self, addr):
        buf, off = self._loc(addr)
        return struct.unpack_from("<H", buf, off)[0]

    def read32(self, addr):
        buf, off = self._loc(addr)
        return struct.unpack_from("<I", buf, off)[0]

    def write8(self, addr, val):
        buf, off = self._loc(addr)
        buf[off] = val & 0xFF

    def write16(self, addr, val):
        buf, off = self._loc(addr)
        struct.pack_into("<H", buf, off, val & 0xFFFF)

    def write32(self, addr, val):
        buf, off = self._loc(addr)
        struct.pack_into("<I", buf, off, val & 0xFFFFFFFF)

    def write_bytes(self, addr, data):
        buf, off = self._loc(addr)
        buf[off : off + len(data)] = data

    def read_bytes(self, addr, n):
        buf, off = self._loc(addr)
        return bytes(buf[off : off + n])


class GTE:
    """PS1 GTE (COP2) model following psx-spx specifications for RTPS, RTPT, NCLIP, AVSZ3, DPCS, NCT, OP."""

    def __init__(self):
        self.dr = [0] * 32
        self.cr = [0] * 32

    def _s16_lo(self, v):
        return s16(v & 0xFFFF)

    def _s16_hi(self, v):
        return s16((v >> 16) & 0xFFFF)

    def read_dr(self, idx):
        if idx == 15:
            return u32(self.dr[14])
        if idx in (1, 3, 5, 8, 9, 10, 11):
            return u32(s16(self.dr[idx]))
        if idx in (7, 16, 17, 18, 19):
            return self.dr[idx] & 0xFFFF
        return u32(self.dr[idx])

    def write_dr(self, idx, val):
        val = u32(val)
        if idx == 15:  # SXYP pushes SXY FIFO
            self.dr[12] = self.dr[13]
            self.dr[13] = self.dr[14]
            self.dr[14] = val
            self.dr[15] = val
        elif idx in (1, 3, 5, 8, 9, 10, 11):
            self.dr[idx] = u32(s16(val))
        elif idx in (7, 16, 17, 18, 19):
            self.dr[idx] = val & 0xFFFF
        else:
            self.dr[idx] = val

    def read_cr(self, idx):
        if idx in (4, 12, 20, 27, 29, 30):
            return u32(s16(self.cr[idx]))
        if idx == 26:  # H is unsigned 16-bit
            return self.cr[idx] & 0xFFFF
        return u32(self.cr[idx])

    def write_cr(self, idx, val):
        val = u32(val)
        if idx in (4, 12, 20, 27, 29, 30):
            self.cr[idx] = u32(s16(val))
        elif idx == 26:
            self.cr[idx] = val & 0xFFFF
        else:
            self.cr[idx] = val

    def _rot_mat(self):
        c = self.cr
        return (
            (self._s16_lo(c[0]), self._s16_hi(c[0]), self._s16_lo(c[1])),
            (self._s16_hi(c[1]), self._s16_lo(c[2]), self._s16_hi(c[2])),
            (self._s16_lo(c[3]), self._s16_hi(c[3]), self._s16_lo(c[4])),
        )

    def _light_mat(self):
        c = self.cr
        return (
            (self._s16_lo(c[8]), self._s16_hi(c[8]), self._s16_lo(c[9])),
            (self._s16_hi(c[9]), self._s16_lo(c[10]), self._s16_hi(c[10])),
            (self._s16_lo(c[11]), self._s16_hi(c[11]), self._s16_lo(c[12])),
        )

    def _color_mat(self):
        c = self.cr
        return (
            (self._s16_lo(c[16]), self._s16_hi(c[16]), self._s16_lo(c[17])),
            (self._s16_hi(c[17]), self._s16_lo(c[18]), self._s16_hi(c[18])),
            (self._s16_lo(c[19]), self._s16_hi(c[19]), self._s16_lo(c[20])),
        )

    def _push_sxy(self, sx, sy):
        sx = clamp(sx, -1024, 1023)
        sy = clamp(sy, -1024, 1023)
        packed = (sx & 0xFFFF) | ((sy & 0xFFFF) << 16)
        self.dr[12] = self.dr[13]
        self.dr[13] = self.dr[14]
        self.dr[14] = packed
        self.dr[15] = packed

    def _push_sz(self, sz):
        sz = clamp(sz, 0, 0xFFFF)
        self.dr[16] = self.dr[17]
        self.dr[17] = self.dr[18]
        self.dr[18] = self.dr[19]
        self.dr[19] = sz

    def _push_rgb(self, r, g, b, code):
        r = clamp(r, 0, 255)
        g = clamp(g, 0, 255)
        b = clamp(b, 0, 255)
        packed = r | (g << 8) | (b << 16) | ((code & 0xFF) << 24)
        self.dr[20] = self.dr[21]
        self.dr[21] = self.dr[22]
        self.dr[22] = packed

    def _div_h_sz3(self, h, sz3):
        if sz3 <= (h >> 1):
            return 0x1FFFF
        # psx-spx accurate enough for integer projection comparison
        q = ((h << 17) + sz3) // (2 * sz3)
        return min(q, 0x1FFFF)

    def _rtps_v(self, v_idx, sf, lm, do_dq):
        vx = self._s16_lo(self.dr[v_idx * 2])
        vy = self._s16_hi(self.dr[v_idx * 2])
        vz = s16(self.dr[v_idx * 2 + 1])
        rm = self._rot_mat()
        trx, try_, trz = s32(self.cr[5]), s32(self.cr[6]), s32(self.cr[7])
        sh = 12 if sf else 0
        m1 = ((trx << 12) + rm[0][0] * vx + rm[0][1] * vy + rm[0][2] * vz) >> sh
        m2 = ((try_ << 12) + rm[1][0] * vx + rm[1][1] * vy + rm[1][2] * vz) >> sh
        m3 = ((trz << 12) + rm[2][0] * vx + rm[2][1] * vy + rm[2][2] * vz) >> sh
        self.dr[25] = u32(m1)
        self.dr[26] = u32(m2)
        self.dr[27] = u32(m3)
        ir_lo = 0 if lm else -0x8000
        ir1 = clamp(m1, ir_lo, 0x7FFF)
        ir2 = clamp(m2, ir_lo, 0x7FFF)
        ir3 = clamp(m3, ir_lo, 0x7FFF)
        self.dr[9] = u32(ir1)
        self.dr[10] = u32(ir2)
        self.dr[11] = u32(ir3)
        sz3_raw = ((trz << 12) + rm[2][0] * vx + rm[2][1] * vy + rm[2][2] * vz) >> 12
        self._push_sz(sz3_raw)
        h = self.cr[26] & 0xFFFF
        div = self._div_h_sz3(h, self.dr[19])
        ofx, ofy = s32(self.cr[24]), s32(self.cr[25])
        sx = (div * ir1 + ofx) >> 16
        sy = (div * ir2 + ofy) >> 16
        self._push_sxy(sx, sy)
        if do_dq:
            dqa = s16(self.cr[27])
            dqb = s32(self.cr[28])
            mac0 = dqa * div + dqb
            self.dr[24] = u32(mac0)
            self.dr[8] = u32(clamp(mac0 >> 12, 0, 0x1000))

    def _dpcs(self, sf, lm):
        sh = 12 if sf else 0
        ir_lo = 0 if lm else -0x8000
        rgbc = self.dr[6]
        r, g, b, code = rgbc & 0xFF, (rgbc >> 8) & 0xFF, (rgbc >> 16) & 0xFF, (rgbc >> 24) & 0xFF
        rfc, gfc, bfc = s32(self.cr[21]), s32(self.cr[22]), s32(self.cr[23])
        ir0 = s16(self.dr[8])
        t1 = clamp(((rfc << 12) - (r << 16)) >> sh, -0x8000, 0x7FFF)
        t2 = clamp(((gfc << 12) - (g << 16)) >> sh, -0x8000, 0x7FFF)
        t3 = clamp(((bfc << 12) - (b << 16)) >> sh, -0x8000, 0x7FFF)
        m1 = ((r << 16) + ir0 * t1) >> sh
        m2 = ((g << 16) + ir0 * t2) >> sh
        m3 = ((b << 16) + ir0 * t3) >> sh
        self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
        self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
        self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
        self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
        self._push_rgb(m1 >> 4, m2 >> 4, m3 >> 4, code)

    def _nccs_v(self, v_idx, sf, lm):
        sh = 12 if sf else 0
        ir_lo = 0 if lm else -0x8000
        vx = self._s16_lo(self.dr[v_idx * 2])
        vy = self._s16_hi(self.dr[v_idx * 2])
        vz = s16(self.dr[v_idx * 2 + 1])
        lm_m = self._light_mat()
        m1 = (lm_m[0][0] * vx + lm_m[0][1] * vy + lm_m[0][2] * vz) >> sh
        m2 = (lm_m[1][0] * vx + lm_m[1][1] * vy + lm_m[1][2] * vz) >> sh
        m3 = (lm_m[2][0] * vx + lm_m[2][1] * vy + lm_m[2][2] * vz) >> sh
        ir1 = clamp(m1, ir_lo, 0x7FFF)
        ir2 = clamp(m2, ir_lo, 0x7FFF)
        ir3 = clamp(m3, ir_lo, 0x7FFF)
        cm = self._color_mat()
        rbk, gbk, bbk = s32(self.cr[13]), s32(self.cr[14]), s32(self.cr[15])
        m1 = ((rbk << 12) + cm[0][0] * ir1 + cm[0][1] * ir2 + cm[0][2] * ir3) >> sh
        m2 = ((gbk << 12) + cm[1][0] * ir1 + cm[1][1] * ir2 + cm[1][2] * ir3) >> sh
        m3 = ((bbk << 12) + cm[2][0] * ir1 + cm[2][1] * ir2 + cm[2][2] * ir3) >> sh
        ir1 = clamp(m1, ir_lo, 0x7FFF)
        ir2 = clamp(m2, ir_lo, 0x7FFF)
        ir3 = clamp(m3, ir_lo, 0x7FFF)
        rgbc = self.dr[6]
        r, g, b, code = rgbc & 0xFF, (rgbc >> 8) & 0xFF, (rgbc >> 16) & 0xFF, (rgbc >> 24) & 0xFF
        m1 = ((r * ir1) << 4) >> sh
        m2 = ((g * ir2) << 4) >> sh
        m3 = ((b * ir3) << 4) >> sh
        self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
        self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
        self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
        self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
        self._push_rgb(m1 >> 4, m2 >> 4, m3 >> 4, code)

    def exec_cmd(self, cmd):
        op = cmd & 0x3F
        sf = (cmd >> 19) & 1
        lm = (cmd >> 10) & 1
        if op == 0x01:  # RTPS
            self._rtps_v(0, sf, lm, True)
        elif op == 0x30:  # RTPT
            self._rtps_v(0, sf, lm, False)
            self._rtps_v(1, sf, lm, False)
            self._rtps_v(2, sf, lm, True)
        elif op == 0x06:  # NCLIP
            sx0, sy0 = self._s16_lo(self.dr[12]), self._s16_hi(self.dr[12])
            sx1, sy1 = self._s16_lo(self.dr[13]), self._s16_hi(self.dr[13])
            sx2, sy2 = self._s16_lo(self.dr[14]), self._s16_hi(self.dr[14])
            mac0 = sx0 * sy1 + sx1 * sy2 + sx2 * sy0 - sx0 * sy2 - sx1 * sy0 - sx2 * sy1
            self.dr[24] = u32(mac0)
        elif op == 0x2D:  # AVSZ3
            zsf3 = s16(self.cr[29])
            mac0 = zsf3 * (self.dr[17] + self.dr[18] + self.dr[19])
            self.dr[24] = u32(mac0)
            self.dr[7] = clamp(mac0 >> 12, 0, 0xFFFF)
        elif op == 0x10:  # DPCS
            self._dpcs(sf, lm)
        elif op == 0x20:  # NCT (alias NCCT)
            self._nccs_v(0, sf, lm)
            self._nccs_v(1, sf, lm)
            self._nccs_v(2, sf, lm)
        elif op == 0x0C:  # OP
            sh = 12 if sf else 0
            ir_lo = 0 if lm else -0x8000
            d1 = self._s16_lo(self.cr[0])
            d2 = self._s16_lo(self.cr[2])
            d3 = self._s16_lo(self.cr[4])
            ir1, ir2, ir3 = s16(self.dr[9]), s16(self.dr[10]), s16(self.dr[11])
            m1 = (d2 * ir3 - d3 * ir2) >> sh
            m2 = (d3 * ir1 - d1 * ir3) >> sh
            m3 = (d1 * ir2 - d2 * ir1) >> sh
            self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
            self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
            self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
            self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
        else:
            raise NotImplementedError(f"GTE command 0x{op:02X} (word 0x{cmd:08X})")


class R3000:
    """Minimal PS1 R3000A interpreter with exact branch delay slots and GTE."""

    def __init__(self, mem, gte):
        self.mem = mem
        self.gte = gte
        self.r = [0] * 32
        self.hi = 0
        self.lo = 0
        self.pc = 0

    def run(self, entry, max_steps=2000000):
        self.pc = u32(entry)
        next_pc = u32(self.pc + 4)
        for _ in range(max_steps):
            if self.pc == HALT_PC:
                return
            insn = self.mem.read32(self.pc)
            cur_pc = self.pc
            self.pc = next_pc
            next_pc = u32(self.pc + 4)

            op = (insn >> 26) & 0x3F
            rs = (insn >> 21) & 0x1F
            rt = (insn >> 16) & 0x1F
            rd = (insn >> 11) & 0x1F
            sa = (insn >> 6) & 0x1F
            fn = insn & 0x3F
            imm = insn & 0xFFFF
            simm = s16(imm)

            if op == 0:  # SPECIAL
                if fn == 0x00:  # sll
                    self.r[rd] = u32(self.r[rt] << sa)
                elif fn == 0x02:  # srl
                    self.r[rd] = u32(self.r[rt] >> sa)
                elif fn == 0x03:  # sra
                    self.r[rd] = u32(s32(self.r[rt]) >> sa)
                elif fn == 0x04:  # sllv
                    self.r[rd] = u32(self.r[rt] << (self.r[rs] & 31))
                elif fn == 0x06:  # srlv
                    self.r[rd] = u32(self.r[rt] >> (self.r[rs] & 31))
                elif fn == 0x07:  # srav
                    self.r[rd] = u32(s32(self.r[rt]) >> (self.r[rs] & 31))
                elif fn == 0x08:  # jr
                    next_pc = u32(self.r[rs])
                elif fn == 0x09:  # jalr
                    target = u32(self.r[rs])
                    self.r[rd] = u32(cur_pc + 8)
                    next_pc = target
                elif fn == 0x10:  # mfhi
                    self.r[rd] = self.hi
                elif fn == 0x11:  # mthi
                    self.hi = self.r[rs]
                elif fn == 0x12:  # mflo
                    self.r[rd] = self.lo
                elif fn == 0x13:  # mtlo
                    self.lo = self.r[rs]
                elif fn == 0x18:  # mult
                    prod = s32(self.r[rs]) * s32(self.r[rt])
                    self.lo = u32(prod)
                    self.hi = u32(prod >> 32)
                elif fn == 0x19:  # multu
                    prod = u32(self.r[rs]) * u32(self.r[rt])
                    self.lo = u32(prod)
                    self.hi = u32(prod >> 32)
                elif fn == 0x1A:  # div
                    a, b = s32(self.r[rs]), s32(self.r[rt])
                    if b == 0:
                        self.lo = 0xFFFFFFFF if a >= 0 else 1
                        self.hi = u32(a)
                    elif a == -0x80000000 and b == -1:
                        self.lo = 0x80000000
                        self.hi = 0
                    else:
                        q = int(a / b)
                        self.lo = u32(q)
                        self.hi = u32(a - q * b)
                elif fn == 0x1B:  # divu
                    a, b = u32(self.r[rs]), u32(self.r[rt])
                    if b == 0:
                        self.lo = 0xFFFFFFFF
                        self.hi = a
                    else:
                        self.lo = u32(a // b)
                        self.hi = u32(a % b)
                elif fn in (0x20, 0x21):  # add / addu
                    self.r[rd] = u32(self.r[rs] + self.r[rt])
                elif fn in (0x22, 0x23):  # sub / subu
                    self.r[rd] = u32(self.r[rs] - self.r[rt])
                elif fn == 0x24:  # and
                    self.r[rd] = self.r[rs] & self.r[rt]
                elif fn == 0x25:  # or
                    self.r[rd] = self.r[rs] | self.r[rt]
                elif fn == 0x26:  # xor
                    self.r[rd] = self.r[rs] ^ self.r[rt]
                elif fn == 0x27:  # nor
                    self.r[rd] = u32(~(self.r[rs] | self.r[rt]))
                elif fn == 0x2A:  # slt
                    self.r[rd] = 1 if s32(self.r[rs]) < s32(self.r[rt]) else 0
                elif fn == 0x2B:  # sltu
                    self.r[rd] = 1 if u32(self.r[rs]) < u32(self.r[rt]) else 0
                elif fn == 0x0D:  # break
                    raise RuntimeError(f"BREAK at 0x{cur_pc:08X}")
                else:
                    raise NotImplementedError(f"SPECIAL fn=0x{fn:02X} at 0x{cur_pc:08X}")
            elif op == 0x01:  # REGIMM
                val = s32(self.r[rs])
                take = (val < 0) if (rt & 1) == 0 else (val >= 0)
                if rt in (0x10, 0x11):
                    self.r[31] = u32(cur_pc + 8)
                if take:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x02:  # j
                next_pc = (self.pc & 0xF0000000) | ((insn & 0x03FFFFFF) << 2)
            elif op == 0x03:  # jal
                self.r[31] = u32(cur_pc + 8)
                next_pc = (self.pc & 0xF0000000) | ((insn & 0x03FFFFFF) << 2)
            elif op == 0x04:  # beq
                if self.r[rs] == self.r[rt]:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x05:  # bne
                if self.r[rs] != self.r[rt]:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x06:  # blez
                if s32(self.r[rs]) <= 0:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x07:  # bgtz
                if s32(self.r[rs]) > 0:
                    next_pc = u32(self.pc + (simm << 2))
            elif op in (0x08, 0x09):  # addi / addiu
                self.r[rt] = u32(self.r[rs] + simm)
            elif op == 0x0A:  # slti
                self.r[rt] = 1 if s32(self.r[rs]) < simm else 0
            elif op == 0x0B:  # sltiu
                self.r[rt] = 1 if u32(self.r[rs]) < u32(simm) else 0
            elif op == 0x0C:  # andi
                self.r[rt] = self.r[rs] & imm
            elif op == 0x0D:  # ori
                self.r[rt] = self.r[rs] | imm
            elif op == 0x0E:  # xori
                self.r[rt] = self.r[rs] ^ imm
            elif op == 0x0F:  # lui
                self.r[rt] = u32(imm << 16)
            elif op == 0x12:  # COP2 (GTE)
                if rs & 0x10:
                    self.gte.exec_cmd(insn)
                elif rs == 0x00:  # mfc2
                    self.r[rt] = self.gte.read_dr(rd)
                elif rs == 0x02:  # cfc2
                    self.r[rt] = self.gte.read_cr(rd)
                elif rs == 0x04:  # mtc2
                    self.gte.write_dr(rd, self.r[rt])
                elif rs == 0x06:  # ctc2
                    self.gte.write_cr(rd, self.r[rt])
                else:
                    raise NotImplementedError(f"COP2 rs=0x{rs:02X} at 0x{cur_pc:08X}")
            elif op == 0x20:  # lb
                self.r[rt] = u32(s8(self.mem.read8(u32(self.r[rs] + simm))))
            elif op == 0x21:  # lh
                self.r[rt] = u32(s16(self.mem.read16(u32(self.r[rs] + simm))))
            elif op == 0x23:  # lw
                self.r[rt] = self.mem.read32(u32(self.r[rs] + simm))
            elif op == 0x24:  # lbu
                self.r[rt] = self.mem.read8(u32(self.r[rs] + simm))
            elif op == 0x25:  # lhu
                self.r[rt] = self.mem.read16(u32(self.r[rs] + simm))
            elif op == 0x22:  # lwl (little-endian)
                addr = u32(self.r[rs] + simm)
                word = self.mem.read32(addr & ~3)
                shift = (3 - (addr & 3)) * 8
                mask = (1 << shift) - 1
                self.r[rt] = u32((self.r[rt] & mask) | (word << shift))
            elif op == 0x26:  # lwr (little-endian)
                addr = u32(self.r[rs] + simm)
                word = self.mem.read32(addr & ~3)
                shift = (addr & 3) * 8
                mask = u32(0xFFFFFFFF << (32 - shift)) if shift else 0
                self.r[rt] = u32((self.r[rt] & mask) | (word >> shift))
            elif op == 0x2A:  # swl (little-endian)
                addr = u32(self.r[rs] + simm)
                aligned = addr & ~3
                word = self.mem.read32(aligned)
                shift = (3 - (addr & 3)) * 8
                mask = u32(0xFFFFFFFF << (32 - shift)) if shift else 0
                self.mem.write32(aligned, u32((word & mask) | (self.r[rt] >> shift)))
            elif op == 0x2E:  # swr (little-endian)
                addr = u32(self.r[rs] + simm)
                aligned = addr & ~3
                word = self.mem.read32(aligned)
                shift = (addr & 3) * 8
                mask = (1 << shift) - 1
                self.mem.write32(aligned, u32((word & mask) | (self.r[rt] << shift)))
            elif op == 0x28:  # sb
                self.mem.write8(u32(self.r[rs] + simm), self.r[rt])
            elif op == 0x29:  # sh
                self.mem.write16(u32(self.r[rs] + simm), self.r[rt])
            elif op == 0x2B:  # sw
                self.mem.write32(u32(self.r[rs] + simm), self.r[rt])
            elif op == 0x32:  # lwc2
                self.gte.write_dr(rt, self.mem.read32(u32(self.r[rs] + simm)))
            elif op == 0x3A:  # swc2
                self.mem.write32(u32(self.r[rs] + simm), self.gte.read_dr(rt))
            else:
                raise NotImplementedError(f"op=0x{op:02X} insn=0x{insn:08X} at 0x{cur_pc:08X}")
            self.r[0] = 0
        raise RuntimeError(f"Exceeded max_steps={max_steps} at pc=0x{self.pc:08X}")


def assemble_and_link(asm_path, tmpdir, base_addr=0x80020000, defs=(), syms=None):
    obj = Path(tmpdir) / (Path(asm_path).stem + "_asm.o")
    elf = Path(tmpdir) / (Path(asm_path).stem + "_asm.elf")
    binp = Path(tmpdir) / (Path(asm_path).stem + "_asm.bin")
    as_cmd = ["mipsel-linux-gnu-as", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-I", str(ROOT), "-I", str(ROOT / "include")]
    for d in defs:
        as_cmd += ["--defsym", d]
    as_cmd += ["-o", str(obj), str(asm_path)]
    subprocess.run(as_cmd, cwd=ROOT, check=True, capture_output=True)
    return _link_obj(obj, elf, binp, base_addr, syms or {})


def compile_and_link(c_path, tmpdir, version="PREVIEWS", cpp_flags="", base_addr=0x80020000, syms=None):
    obj = Path(tmpdir) / (Path(c_path).stem + "_c.o")
    elf = Path(tmpdir) / (Path(c_path).stem + "_c.elf")
    binp = Path(tmpdir) / (Path(c_path).stem + "_c.bin")
    env = dict(os.environ, FF7D_VERSION=version, FF7D_OBJ_CACHE="", FF7D_CPP_FLAGS=cpp_flags)
    subprocess.run([str(ROOT / "tools/scripts/cc.sh"), str(c_path), str(obj)], cwd=ROOT, env=env, check=True, capture_output=True)
    return _link_obj(obj, elf, binp, base_addr, syms or {})


def _link_obj(obj, elf, binp, base_addr, syms):
    ld_script = Path(elf).with_suffix(".ld")
    ld_script.write_text(
        f"SECTIONS {{\n"
        f"  . = {hex(base_addr)};\n"
        f"  .text : {{ *(.text*) }}\n"
        f"  .rodata : {{ *(.rodata*) }}\n"
        f"  .data : {{ *(.data*) *(.sdata*) }}\n"
        f"  .bss : {{ *(.bss*) *(.sbss*) *(COMMON) }}\n"
        f"  /DISCARD/ : {{ *(*) }}\n"
        f"}}\n"
    )
    ld_cmd = ["mipsel-linux-gnu-ld", "-EL", "-T", str(ld_script)]
    for k, v in syms.items():
        ld_cmd += ["--defsym", f"{k}={hex(v)}"]
    ld_cmd += ["-o", str(elf), str(obj)]
    subprocess.run(ld_cmd, cwd=ROOT, check=True, capture_output=True)
    subprocess.run(["mipsel-linux-gnu-objcopy", "-O", "binary", str(elf), str(binp)], check=True, capture_output=True)
    nm = subprocess.check_output(["mipsel-linux-gnu-nm", "-n", str(elf)], text=True)
    sym_map = {}
    for line in nm.splitlines():
        parts = line.split()
        if len(parts) >= 3:
            sym_map[parts[2]] = int(parts[0], 16)
    return binp.read_bytes(), sym_map


def call_fn(mem, gte, entry, args=(), sp=0x801F0000):
    cpu = R3000(mem, gte)
    cpu.r[29] = sp
    cpu.r[31] = HALT_PC
    for i, a in enumerate(args[:4]):
        cpu.r[4 + i] = u32(a)
    cpu.run(entry)
    return cpu.r[2]


def random_gte(rng):
    g = GTE()
    # Reasonable rotation/light/color matrices and projection params
    for i in range(5):
        g.cr[i] = u32((rng.randint(-4096, 4096) & 0xFFFF) | ((rng.randint(-4096, 4096) & 0xFFFF) << 16))
    g.cr[5] = u32(rng.randint(-2000, 2000))
    g.cr[6] = u32(rng.randint(-2000, 2000))
    g.cr[7] = u32(rng.randint(200, 6000))
    for i in range(8, 13):
        g.cr[i] = u32((rng.randint(-4096, 4096) & 0xFFFF) | ((rng.randint(-4096, 4096) & 0xFFFF) << 16))
    for i in range(13, 16):
        g.cr[i] = u32(rng.randint(0, 4096))
    for i in range(16, 21):
        g.cr[i] = u32((rng.randint(-4096, 4096) & 0xFFFF) | ((rng.randint(-4096, 4096) & 0xFFFF) << 16))
    for i in range(21, 24):
        g.cr[i] = u32(rng.randint(0, 4096))
    g.cr[24] = u32(160 << 16)  # OFX
    g.cr[25] = u32(120 << 16)  # OFY
    g.cr[26] = rng.randint(120, 400)  # H
    g.cr[27] = u32(s16(rng.randint(-2000, 2000)))  # DQA
    g.cr[28] = u32(rng.randint(-0x100000, 0x1000000))  # DQB
    g.cr[29] = u32(0x0555)  # ZSF3 (1/3 in 4.12)
    g.cr[30] = u32(0x0400)  # ZSF4
    return g


def clone_gte(g):
    c = GTE()
    c.dr = list(g.dr)
    c.cr = list(g.cr)
    return c


def make_random_lzss_stream(rng, target_bytes):
    """Build a valid FF7 LZSS compressed stream with literals, back-refs, and pre-start zero fills."""
    body = bytearray()
    out_len = 0
    while len(body) < target_bytes:
        flag_pos = len(body)
        body.append(0)
        flags = 0
        for bit in range(8):
            if len(body) >= target_bytes:
                break
            if rng.random() < 0.55 or out_len == 0:
                flags |= 1 << bit
                body.append(rng.randint(0, 255))
                out_len += 1
            else:
                # 2-byte reference
                if rng.random() < 0.15 and out_len < 32:
                    # trigger pre-start zero-fill occasionally
                    back = rng.randint(out_len + 1, out_len + 8)
                else:
                    back = rng.randint(1, min(out_len, 4095))
                offset = ((out_len - back) + 0xFEE) & 0xFFF
                n = rng.randint(0, 15)
                body.append(offset & 0xFF)
                body.append(((offset >> 4) & 0xF0) | n)
                out_len += n + 3
        body[flag_pos] = flags
    return struct.pack("<I", len(body)) + bytes(body)


def verify_lzss(trials, seed, version="PREVIEWS"):
    rng = random.Random(seed)
    asm_file = ROOT / f"src/{version}/main/lzss.s"
    c_file = ROOT / "nonmatching/PREVIEWS/main/lzss.c"
    cpp_flags = "-DVERSION_SAMPLER" if version == "SAMPLER" else ""
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(asm_file, td)
        c_bin, c_sym = compile_and_link(c_file, td, version=version, cpp_flags=cpp_flags)

        # 1. SysCdromGetPackPointer
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            pack = 0x80080000
            n = rng.randint(1, 32)
            tbl = b"".join(struct.pack("<I", rng.randint(0, 0x40000)) for _ in range(n))
            m1.write_bytes(pack, tbl)
            m2.write_bytes(pack, tbl)
            idx = rng.randint(0, n - 1)
            r1 = call_fn(m1, GTE(), a_sym["SysCdromGetPackPointer"], (pack, idx))
            r2 = call_fn(m2, GTE(), c_sym["SysCdromGetPackPointer"], (pack, idx))
            assert r1 == r2, f"SysCdromGetPackPointer mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"

        # 2. SysCdromSetLzsExtract + SysCdromContinueLzsExtract (covers Suspend + LzsExtract)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            # Include multi-chunk streams (> 0x4800) on 2% of trials to exercise suspend/resume!
            size = rng.randint(0x4900, 0x9600) if (t % 50 == 0) else rng.randint(8, 256)
            stream = make_random_lzss_stream(rng, size)
            src, dst = 0x80060000, 0x80090000
            m1.write_bytes(src, stream)
            m2.write_bytes(src, stream)
            call_fn(m1, GTE(), a_sym["SysCdromSetLzsExtract"], (src, dst))
            call_fn(m2, GTE(), c_sym["SysCdromSetLzsExtract"], (src, dst))
            for step in range(20):
                r1 = call_fn(m1, GTE(), a_sym["SysCdromContinueLzsExtract"])
                r2 = call_fn(m2, GTE(), c_sym["SysCdromContinueLzsExtract"])
                assert r1 == r2, f"LZSS({version}) return mismatch trial {t} step {step}: {r1} vs {r2}"
                if r1 == 0:
                    break
            else:
                raise AssertionError("LZSS did not terminate")
            # Compare entire output window
            out_n = 0x40000 if size > 0x4000 else 0x2000
            b1 = m1.read_bytes(dst, out_n)
            b2 = m2.read_bytes(dst, out_n)
            assert b1 == b2, f"LZSS({version}) output mismatch trial {t} (size={size})"
    return f"lzss ({version}): 5 functions x {trials} trials OK"


def verify_highway(trials, seed):
    rng = random.Random(seed)
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / "src/retail/highway/project.s", td)
        c_bin, c_sym = compile_and_link(ROOT / "nonmatching/retail/highway/project.c", td)

        def setup():
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            return m1, m2, clone_gte(g), clone_gte(g)

        def rand_tri():
            vals = [rng.randint(-1500, 1500) for _ in range(12)]
            cols = [rng.randint(0, 0xFFFFFFFF) for _ in range(3)]
            return struct.pack("<12h3I", *vals, *cols)

        def rand_textri():
            vals = [rng.randint(-1500, 1500) for _ in range(12)]
            extra = [rng.randint(0, 0xFFFFFFFF) for _ in range(4)]
            return struct.pack("<12h4I", *vals, *extra)

        # 1 & 2. HighwayDrawModelTris & HighwayDrawBackdropTris
        for fn in ("HighwayDrawModelTris", "HighwayDrawBackdropTris"):
            for t in range(trials):
                m1, m2, g1, g2 = setup()
                tris_addr, prim_addr, ot_addr, model_addr, args_addr = 0x80060000, 0x80070000, 0x80080000, 0x80050000, 0x80050100
                ntri = rng.randint(1, 5)
                tri_data = b"".join(rand_tri() for _ in range(ntri))
                # Pre-init G3 packet tags with length 6
                prim_init = b"".join(struct.pack("<I", 0x06000000) + b"\x00" * 24 for _ in range(ntri + 1))
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(4098))
                model_data = struct.pack("<5h", 0, 0, ntri, 0, 0)
                args_data = struct.pack("<4I", tris_addr, prim_addr, ot_addr, model_addr)
                for m in (m1, m2):
                    m.write_bytes(tris_addr, tri_data)
                    m.write_bytes(prim_addr, prim_init)
                    m.write_bytes(ot_addr, ot_init)
                    m.write_bytes(model_addr, model_data)
                    m.write_bytes(args_addr, args_data)
                r1 = call_fn(m1, g1, a_sym[fn], (args_addr,))
                r2 = call_fn(m2, g2, c_sym[fn], (args_addr,))
                assert r1 == r2, f"{fn} ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
                drawn = ((r1 & 0xFFFFFF) - (prim_addr & 0xFFFFFF))
                assert m1.read_bytes(prim_addr, drawn) == m2.read_bytes(prim_addr, drawn), f"{fn} prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 4098 * 4) == m2.read_bytes(ot_addr, 4098 * 4), f"{fn} OT mismatch trial {t}"

        # 3..6. HighwayDrawBackdropGT3, BackdropFT3, DepthGT3, DepthFT3
        for fn, psize, tag_len in (
            ("HighwayDrawBackdropGT3", 40, 9),
            ("HighwayDrawBackdropFT3", 32, 7),
            ("HighwayDrawDepthGT3", 40, 9),
            ("HighwayDrawDepthFT3", 32, 7),
        ):
            for t in range(trials):
                m1, m2, g1, g2 = setup()
                tri_addr, prim_addr, ot_addr = 0x80060000, 0x80070000, 0x80080000
                td_bytes = rand_textri()
                p_init = struct.pack("<I", tag_len << 24) + b"\x00" * (psize - 4)
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x10000))
                for m in (m1, m2):
                    m.write_bytes(tri_addr, td_bytes)
                    m.write_bytes(prim_addr, p_init)
                    m.write_bytes(ot_addr, ot_init)
                r1 = call_fn(m1, g1, a_sym[fn], (tri_addr, prim_addr, ot_addr))
                r2 = call_fn(m2, g2, c_sym[fn], (tri_addr, prim_addr, ot_addr))
                assert r1 == r2, f"{fn} ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
                if (r1 & 0xFFFFFF) != (prim_addr & 0xFFFFFF):
                    assert m1.read_bytes(prim_addr, psize) == m2.read_bytes(prim_addr, psize), f"{fn} prim mismatch trial {t}"
                    assert m1.read_bytes(ot_addr, 0x10000 * 4) == m2.read_bytes(ot_addr, 0x10000 * 4), f"{fn} OT mismatch trial {t}"

        # 7. HighwayProject3Points
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            pts_addr, scr_addr = 0x80060000, 0x80070000
            pts = struct.pack("<12h", *(rng.randint(-2000, 2000) for _ in range(12)))
            for m in (m1, m2):
                m.write_bytes(pts_addr, pts)
            call_fn(m1, g1, a_sym["HighwayProject3Points"], (pts_addr, scr_addr))
            call_fn(m2, g2, c_sym["HighwayProject3Points"], (pts_addr, scr_addr))
            assert m1.read_bytes(scr_addr, 12) == m2.read_bytes(scr_addr, 12), f"HighwayProject3Points mismatch trial {t}"

        # 8. HighwayCopyQuadUVs
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            tbl_addr, uv_addr, prim_addr = 0x80060000, 0x80061000, 0x80070000
            tbl = [0] * 24
            for idx in (4, 5, 20, 21):
                tbl[idx] = rng.randint(-1000, 6000)
            uvs = [rng.randint(0, 0xFFFFFFFF) for _ in range(4)]
            for m in (m1, m2):
                m.write_bytes(tbl_addr, struct.pack("<24i", *tbl))
                m.write_bytes(uv_addr, struct.pack("<4I", *uvs))
            r1 = call_fn(m1, g1, a_sym["HighwayCopyQuadUVs"], (tbl_addr, uv_addr, 0, prim_addr))
            r2 = call_fn(m2, g2, c_sym["HighwayCopyQuadUVs"], (tbl_addr, uv_addr, 0, prim_addr))
            assert r1 == r2, f"HighwayCopyQuadUVs ret mismatch trial {t}"
            assert m1.read_bytes(prim_addr, 40) == m2.read_bytes(prim_addr, 40), f"HighwayCopyQuadUVs prim mismatch trial {t}"
    return f"highway/project: 8 functions x {trials} trials OK"


def verify_jet(trials, seed):
    rng = random.Random(seed)
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / "src/retail/jet/project.s", td)
        c_bin, c_sym = compile_and_link(ROOT / "nonmatching/retail/jet/project.c", td)

        def setup():
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            return m1, m2, clone_gte(g), clone_gte(g)

        def rand_tri():
            vals = [rng.randint(-1500, 1500) for _ in range(12)]
            cols = [rng.randint(0, 0xFFFFFFFF) for _ in range(3)]
            return struct.pack("<12h3I", *vals, *cols)

        # 1. JetProjectBox
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            pts_addr, scr_addr = 0x80060000, 0x80070000
            pts = struct.pack("<36h", *(rng.randint(-2000, 2000) for _ in range(36)))
            for m in (m1, m2):
                m.write_bytes(pts_addr, pts)
            call_fn(m1, g1, a_sym["JetProjectBox"], (pts_addr, scr_addr))
            call_fn(m2, g2, c_sym["JetProjectBox"], (pts_addr, scr_addr))
            assert m1.read_bytes(scr_addr, 32) == m2.read_bytes(scr_addr, 32), f"JetProjectBox mismatch trial {t}"

        # 2. JetProject3Points
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            pts_addr, scr_addr = 0x80060000, 0x80070000
            pts = struct.pack("<12h", *(rng.randint(-2000, 2000) for _ in range(12)))
            for m in (m1, m2):
                m.write_bytes(pts_addr, pts)
            call_fn(m1, g1, a_sym["JetProject3Points"], (pts_addr, scr_addr))
            call_fn(m2, g2, c_sym["JetProject3Points"], (pts_addr, scr_addr))
            assert m1.read_bytes(scr_addr, 12) == m2.read_bytes(scr_addr, 12), f"JetProject3Points mismatch trial {t}"

        # 3 & 4. JetDrawModelTris & JetDrawModelTrisUI
        for fn in ("JetDrawModelTris", "JetDrawModelTrisUI"):
            for t in range(trials):
                m1, m2, g1, g2 = setup()
                tris_addr, prim_addr, ot_addr, model_addr, args_addr = 0x80060000, 0x80070000, 0x80080000, 0x80050000, 0x80050100
                ntri = rng.randint(1, 5)
                tri_data = b"".join(rand_tri() for _ in range(ntri))
                prim_init = b"".join(struct.pack("<I", 0x06000000) + b"\x00" * 24 for _ in range(ntri + 1))
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(4098))
                model_data = struct.pack("<5h", 0, 0, ntri, 0, 0)
                args_data = struct.pack("<4I", tris_addr, prim_addr, ot_addr, model_addr)
                for m in (m1, m2):
                    m.write_bytes(tris_addr, tri_data)
                    m.write_bytes(prim_addr, prim_init)
                    m.write_bytes(ot_addr, ot_init)
                    m.write_bytes(model_addr, model_data)
                    m.write_bytes(args_addr, args_data)
                r1 = call_fn(m1, g1, a_sym[fn], (args_addr,))
                r2 = call_fn(m2, g2, c_sym[fn], (args_addr,))
                assert r1 == r2, f"{fn} ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
                drawn = (r1 & 0xFFFFFF) - (prim_addr & 0xFFFFFF)
                assert m1.read_bytes(prim_addr, drawn) == m2.read_bytes(prim_addr, drawn), f"{fn} prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 4098 * 4) == m2.read_bytes(ot_addr, 4098 * 4), f"{fn} OT mismatch trial {t}"

        # 5. JetDrawTriangle
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            tri_addr, prim_addr, ot_addr = 0x80060000, 0x80070000, 0x80080000
            td_bytes = rand_tri()
            p_init = struct.pack("<I", 0x06000000) + b"\x00" * 24
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(4098))
            for m in (m1, m2):
                m.write_bytes(tri_addr, td_bytes)
                m.write_bytes(prim_addr, p_init)
                m.write_bytes(ot_addr, ot_init)
            r1 = call_fn(m1, g1, a_sym["JetDrawTriangle"], (tri_addr, prim_addr, ot_addr, tri_addr))
            r2 = call_fn(m2, g2, c_sym["JetDrawTriangle"], (tri_addr, prim_addr, ot_addr, tri_addr))
            assert r1 == r2, f"JetDrawTriangle ret mismatch trial {t}"
            if (r1 & 0xFFFFFF) != (prim_addr & 0xFFFFFF):
                assert m1.read_bytes(prim_addr, 28) == m2.read_bytes(prim_addr, 28), f"JetDrawTriangle prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 4098 * 4) == m2.read_bytes(ot_addr, 4098 * 4), f"JetDrawTriangle OT mismatch trial {t}"

        # 6. JetDrawTrackQuad
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            left_addr, right_addr, prim_addr, ot_addr = 0x80060000, 0x80061000, 0x80070000, 0x80080000
            lpts = struct.pack("<40h", *(rng.randint(-1500, 1500) for _ in range(40)))
            rpts = struct.pack("<40h", *(rng.randint(-1500, 1500) for _ in range(40)))
            p_init = struct.pack("<I", 0x09000000) + b"\x00" * 36
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(4098))
            for m in (m1, m2):
                m.write_bytes(left_addr, lpts)
                m.write_bytes(right_addr, rpts)
                m.write_bytes(prim_addr, p_init)
                m.write_bytes(ot_addr, ot_init)
            r1 = call_fn(m1, g1, a_sym["JetDrawTrackQuad"], (left_addr, prim_addr, ot_addr, right_addr))
            r2 = call_fn(m2, g2, c_sym["JetDrawTrackQuad"], (left_addr, prim_addr, ot_addr, right_addr))
            assert r1 == r2, f"JetDrawTrackQuad ret mismatch trial {t}"
            if (r1 & 0xFFFFFF) != (prim_addr & 0xFFFFFF):
                assert m1.read_bytes(prim_addr, 40) == m2.read_bytes(prim_addr, 40), f"JetDrawTrackQuad prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 4098 * 4) == m2.read_bytes(ot_addr, 4098 * 4), f"JetDrawTrackQuad OT mismatch trial {t}"
    return f"jet/project: 6 functions x {trials} trials OK"


def verify_world(trials, seed):
    rng = random.Random(seed)
    syms = {
        "g_WorldTrackLastTriangle": 0x80050000,
        "g_WorldCenterDistance": 0x80050004,
        "g_WorldPaletteDistance": 0x80050008,
        "g_WorldTiltInput": 0x8005000C,
        "g_WorldOt": 0x80050010,
        "g_WorldPalettes": 0x800BD148,
    }
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / "src/retail/world/world_terrain_draw.s", td, defs=("RETAIL_USA=1",), syms=syms)
        c_bin, c_sym = compile_and_link(ROOT / "nonmatching/retail/world/world_terrain_draw.c", td, syms=syms)

        def setup():
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            return m1, m2, clone_gte(g), clone_gte(g)

        # 1. WorldTransformVertices
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            v_addr = 0x80060000
            verts = struct.pack("<488h", *(rng.randint(-3000, 3000) for _ in range(488)))
            dist = rng.randint(0, 4000)
            for m in (m1, m2):
                m.write_bytes(v_addr, verts)
            call_fn(m1, g1, a_sym["WorldTransformVertices"], (v_addr, dist))
            call_fn(m2, g2, c_sym["WorldTransformVertices"], (v_addr, dist))
            assert m1.scratch == m2.scratch, f"WorldTransformVertices scratchpad mismatch trial {t}"

        # 2. WorldProjectVertices
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            scr = struct.pack("<504h", *(rng.randint(-3000, 3000) for _ in range(504)))
            m1.scratch[: len(scr)] = scr
            m2.scratch[: len(scr)] = scr
            call_fn(m1, g1, a_sym["WorldProjectVertices"])
            call_fn(m2, g2, c_sym["WorldProjectVertices"])
            assert m1.scratch == m2.scratch, f"WorldProjectVertices scratchpad mismatch trial {t}"

        # 3. WorldDrawTriangles
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            # Pre-populate scratchpad with projected vertices & flags
            scr = bytearray(0x400)
            for i in range(126):
                x = rng.randint(-60, 380) & 0xFFFF
                y = rng.randint(-60, 300) & 0xFFFF
                sz = rng.randint(16, 20000)
                struct.pack_into("<HHHBB", scr, i * 8, x, y, sz, 1 if x < 320 else 0, 1 if y < 240 else 0)
            m1.scratch[:] = scr
            m2.scratch[:] = scr

            tri_addr, norm_addr, prim_addr, ot_addr = 0x80060000, 0x80062000, 0x80070000, 0x80080000
            ntri = rng.randint(1, 6)
            tris = bytearray()
            for _ in range(ntri):
                tris += struct.pack(
                    "<12B",
                    rng.randint(0, 125), rng.randint(0, 125), rng.randint(0, 125), rng.randint(0, 255),
                    rng.randint(0, 255), rng.randint(0, 255), rng.randint(0, 255), rng.randint(0, 255),
                    rng.randint(0, 255), rng.randint(0, 255), rng.randint(0, 255), rng.randint(0, 255),
                )
            norms = struct.pack("<512h", *(rng.randint(-4096, 4096) for _ in range(512)))
            prims = b"".join(struct.pack("<II", 0x09000000, 0x34808080) + b"\x00" * 32 for _ in range(ntri))
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x4000))
            pals = b"".join(struct.pack("<I", rng.randint(0, 0xFFFFFFFF)) for _ in range(512))
            track_last = tri_addr + rng.randint(0, ntri - 1) * 12 if rng.random() < 0.5 else 0
            center_dist = rng.randint(1000, 15000)
            pal_dist = rng.choice([0, rng.randint(1000, 16000)])
            for m in (m1, m2):
                m.write_bytes(tri_addr, tris)
                m.write_bytes(norm_addr, norms)
                m.write_bytes(prim_addr, prims)
                m.write_bytes(ot_addr, ot_init)
                m.write_bytes(0x800BD148, pals)
                m.write32(0x80050000, track_last)
                m.write32(0x80050004, center_dist)
                m.write32(0x80050008, pal_dist)
                m.write32(0x8005000C, 0)
                m.write32(0x80050010, ot_addr)
            end_addr = tri_addr + ntri * 12
            call_fn(m1, g1, a_sym["WorldDrawTriangles"], (tri_addr, end_addr, norm_addr, prim_addr))
            call_fn(m2, g2, c_sym["WorldDrawTriangles"], (tri_addr, end_addr, norm_addr, prim_addr))
            assert m1.read_bytes(prim_addr, ntri * 40) == m2.read_bytes(prim_addr, ntri * 40), f"WorldDrawTriangles prim mismatch trial {t}"
            assert m1.read_bytes(ot_addr, 0x4000 * 4) == m2.read_bytes(ot_addr, 0x4000 * 4), f"WorldDrawTriangles OT mismatch trial {t}"
            assert m1.read_bytes(0x80050000, 16) == m2.read_bytes(0x80050000, 16), f"WorldDrawTriangles globals mismatch trial {t}"

        # 4. WorldTriangleContains
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            scr = bytearray(0x400)
            for i in range(16):
                struct.pack_into("<4h", scr, i * 8, rng.randint(-1000, 1000), rng.randint(-500, 500), rng.randint(-1000, 1000), 0)
            m1.scratch[:] = scr
            m2.scratch[:] = scr
            tri_addr, pos_addr, h_addr = 0x80060000, 0x80060100, 0x80060200
            i0, i1, i2 = rng.randint(0, 15), rng.randint(0, 15), rng.randint(0, 15)
            tri = struct.pack("<12B", i0, i1, i2, 0, 0, 0, 0, 0, 0, 0, 0, 0)
            # Bias half of trials near triangle centroid so inside-case is well-exercised
            if t % 2 == 0:
                x0, _, z0 = struct.unpack_from("<3h", scr, i0 * 8)
                x1, _, z1 = struct.unpack_from("<3h", scr, i1 * 8)
                x2, _, z2 = struct.unpack_from("<3h", scr, i2 * 8)
                px = (x0 + x1 + x2) // 3
                pz = (z0 + z1 + z2) // 3
            else:
                px, pz = rng.randint(-1000, 1000), rng.randint(-1000, 1000)
            pos = struct.pack("<4h", px, 0, pz, 0)
            for m in (m1, m2):
                m.write_bytes(tri_addr, tri)
                m.write_bytes(pos_addr, pos)
                m.write32(h_addr, 0xDEADBEEF)
            r1 = call_fn(m1, g1, a_sym["WorldTriangleContains"], (tri_addr, pos_addr, h_addr))
            r2 = call_fn(m2, g2, c_sym["WorldTriangleContains"], (tri_addr, pos_addr, h_addr))
            assert r1 == r2, f"WorldTriangleContains ret mismatch trial {t}: {r1} vs {r2}"
            assert m1.read32(h_addr) == m2.read32(h_addr), f"WorldTriangleContains height mismatch trial {t}: {s32(m1.read32(h_addr))} vs {s32(m2.read32(h_addr))}"
    return f"world/world_terrain_draw: 4 functions x {trials} trials OK"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--trials", type=int, default=3000)
    ap.add_argument("--seed", type=int, default=20261225)
    args = ap.parse_args()
    for fn in (
        lambda: verify_lzss(args.trials, args.seed, "PREVIEWS"),
        lambda: verify_lzss(args.trials, args.seed + 1, "SAMPLER"),
        lambda: verify_highway(args.trials, args.seed + 2),
        lambda: verify_jet(args.trials, args.seed + 3),
        lambda: verify_world(args.trials, args.seed + 4),
    ):
        print(fn(), flush=True)


if __name__ == "__main__":
    main()
