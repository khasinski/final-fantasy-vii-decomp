#!/usr/bin/env python3
"""R3000 + PS1 GTE (psx-spx) interpreter and random-input equivalence verifier
for handwritten assembly (.s) vs C equivalents in nonmatching/.

Usage:
    python3 tools/scripts/verify_nonmatching_equiv.py [--trials 3000]
"""
import argparse
import os
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from overlay_io import overlay_sources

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
    """PS1 GTE (COP2) model following psx-spx specifications for RTPS, RTPT, NCLIP, AVSZ3, DPCS, NCT, OP, SQR."""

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
        if idx == 30:  # LZCS: count leading copies of the sign bit in LZCR.
            self.dr[30] = val
            magnitude = val ^ 0xFFFFFFFF if val & 0x80000000 else val
            self.dr[31] = 32 - magnitude.bit_length()
        elif idx == 31:  # LZCR is read-only.
            return
        elif idx == 15:  # SXYP pushes SXY FIFO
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
            self.cr[31] |= 1 << 17  # divide overflow
            return 0x1FFFF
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
        if sz3_raw < 0 or sz3_raw > 0xFFFF:
            self.cr[31] |= 1 << 18  # SZ3 saturated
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

    def _dpcs_from(self, rgbc, sf, lm):
        sh = 12 if sf else 0
        ir_lo = 0 if lm else -0x8000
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

    def _dpcs(self, sf, lm):
        self._dpcs_from(self.dr[6], sf, lm)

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
        self.cr[31] = 0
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
        elif op == 0x2E:  # AVSZ4
            zsf4 = s16(self.cr[30])
            mac0 = zsf4 * (self.dr[16] + self.dr[17] + self.dr[18] + self.dr[19])
            self.dr[24] = u32(mac0)
            self.dr[7] = clamp(mac0 >> 12, 0, 0xFFFF)
        elif op == 0x10:  # DPCS
            self._dpcs(sf, lm)
        elif op == 0x2A:  # DPCT (depth cue triple from RGB0 FIFO)
            self._dpcs_from(self.dr[20], sf, lm)
            self._dpcs_from(self.dr[20], sf, lm)
            self._dpcs_from(self.dr[20], sf, lm)
        elif op == 0x12:  # MVMVA
            mx = (cmd >> 17) & 3
            vx_sel = (cmd >> 15) & 3
            cv = (cmd >> 13) & 3
            sh = 12 if sf else 0
            ir_lo = 0 if lm else -0x8000
            if mx == 0:
                mat = self._rot_mat()
            elif mx == 1:
                mat = self._light_mat()
            elif mx == 2:
                mat = self._color_mat()
            else:
                mat = ((0, 0, 0), (0, 0, 0), (0, 0, 0))
            if vx_sel < 3:
                vx = self._s16_lo(self.dr[vx_sel * 2])
                vy = self._s16_hi(self.dr[vx_sel * 2])
                vz = s16(self.dr[vx_sel * 2 + 1])
            else:
                vx, vy, vz = s16(self.dr[9]), s16(self.dr[10]), s16(self.dr[11])
            if cv == 0:
                tx, ty, tz = s32(self.cr[5]), s32(self.cr[6]), s32(self.cr[7])
            elif cv == 1:
                tx, ty, tz = s32(self.cr[13]), s32(self.cr[14]), s32(self.cr[15])
            elif cv == 2:
                tx, ty, tz = s32(self.cr[21]), s32(self.cr[22]), s32(self.cr[23])
            else:
                tx, ty, tz = 0, 0, 0
            m1 = ((tx << 12) + mat[0][0] * vx + mat[0][1] * vy + mat[0][2] * vz) >> sh
            m2 = ((ty << 12) + mat[1][0] * vx + mat[1][1] * vy + mat[1][2] * vz) >> sh
            m3 = ((tz << 12) + mat[2][0] * vx + mat[2][1] * vy + mat[2][2] * vz) >> sh
            self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
            self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
            self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
            self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
        elif op == 0x3D:  # GPF
            sh = 12 if sf else 0
            ir_lo = 0 if lm else -0x8000
            ir0 = s16(self.dr[8])
            m1 = (ir0 * s16(self.dr[9])) >> sh
            m2 = (ir0 * s16(self.dr[10])) >> sh
            m3 = (ir0 * s16(self.dr[11])) >> sh
            self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
            self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
            self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
            self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
            self._push_rgb(m1 >> 4, m2 >> 4, m3 >> 4, (self.dr[6] >> 24) & 0xFF)
        elif op == 0x3E:  # GPL
            sh = 12 if sf else 0
            ir_lo = 0 if lm else -0x8000
            ir0 = s16(self.dr[8])
            m1 = ((s32(self.dr[25]) << sh) + ir0 * s16(self.dr[9])) >> sh
            m2 = ((s32(self.dr[26]) << sh) + ir0 * s16(self.dr[10])) >> sh
            m3 = ((s32(self.dr[27]) << sh) + ir0 * s16(self.dr[11])) >> sh
            self.dr[25], self.dr[26], self.dr[27] = u32(m1), u32(m2), u32(m3)
            self.dr[9] = u32(clamp(m1, ir_lo, 0x7FFF))
            self.dr[10] = u32(clamp(m2, ir_lo, 0x7FFF))
            self.dr[11] = u32(clamp(m3, ir_lo, 0x7FFF))
            self._push_rgb(m1 >> 4, m2 >> 4, m3 >> 4, (self.dr[6] >> 24) & 0xFF)
        elif op == 0x20:  # NCT (alias NCCT)
            self._nccs_v(0, sf, lm)
            self._nccs_v(1, sf, lm)
            self._nccs_v(2, sf, lm)
        elif op == 0x28:  # SQR, used by VectorNormal on the racer's heading
            for i in range(3):
                value = s16(self.dr[9 + i])
                square = (value * value) >> (12 if sf else 0)
                self.dr[25 + i] = square
                if square > 0x7FFF:
                    self.cr[31] |= 1 << (24 - i)
                self.dr[9 + i] = min(square, 0x7FFF)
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
        if self.cr[31] & 0x7F87E000:
            self.cr[31] |= 0x80000000


class R3000:
    """Minimal PS1 R3000A interpreter with exact branch delay slots, GTE, and branch coverage."""

    def __init__(self, mem, gte, branch_trace=None):
        self.mem = mem
        self.gte = gte
        self.branch_trace = branch_trace
        self.r = [0] * 32
        self.hi = 0
        self.lo = 0
        self.pc = 0

    def run(self, entry, max_steps=2000000, *, services=None):
        self.pc = u32(entry)
        next_pc = u32(self.pc + 4)
        for _ in range(max_steps):
            if self.pc == HALT_PC:
                return
            # Test fixtures may supply a BIOS or device call at its linked address.
            # The caller's branch delay slot has already run. Return through $ra.
            if services and self.pc in services:
                self.r[2] = u32(services[self.pc](*self.r[4:8]))
                self.pc = self.r[31]
                next_pc = u32(self.pc + 4)
                continue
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
                if self.branch_trace is not None and rs != 0:
                    self.branch_trace.add((cur_pc, take))
                if take:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x02:  # j
                next_pc = (self.pc & 0xF0000000) | ((insn & 0x03FFFFFF) << 2)
            elif op == 0x03:  # jal
                self.r[31] = u32(cur_pc + 8)
                next_pc = (self.pc & 0xF0000000) | ((insn & 0x03FFFFFF) << 2)
            elif op == 0x04:  # beq
                take = self.r[rs] == self.r[rt]
                if self.branch_trace is not None and rs != rt:
                    self.branch_trace.add((cur_pc, take))
                if take:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x05:  # bne
                take = self.r[rs] != self.r[rt]
                if self.branch_trace is not None and rs != rt:
                    self.branch_trace.add((cur_pc, take))
                if take:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x06:  # blez
                take = s32(self.r[rs]) <= 0
                if self.branch_trace is not None and rs != 0:
                    self.branch_trace.add((cur_pc, take))
                if take:
                    next_pc = u32(self.pc + (simm << 2))
            elif op == 0x07:  # bgtz
                take = s32(self.r[rs]) > 0
                if self.branch_trace is not None and rs != 0:
                    self.branch_trace.add((cur_pc, take))
                if take:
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
    return compile_and_link_many([c_path], tmpdir, version=version, cpp_flags=cpp_flags, base_addr=base_addr, syms=syms)


def compile_and_link_many(c_paths, tmpdir, version="PREVIEWS", cpp_flags="", base_addr=0x80020000, syms=None):
    objs = []
    env = dict(os.environ, FF7D_VERSION=version, FF7D_OBJ_CACHE="", FF7D_CPP_FLAGS=cpp_flags)
    for i, c_path in enumerate(c_paths):
        obj = Path(tmpdir) / f"{Path(c_path).stem}_{i}_c.o"
        subprocess.run([str(ROOT / "tools/scripts/cc.sh"), str(c_path), str(obj)], cwd=ROOT, env=env, check=True, capture_output=True)
        objs.append(obj)
    elf = Path(tmpdir) / f"{Path(c_paths[0]).stem}_c.elf"
    binp = Path(tmpdir) / f"{Path(c_paths[0]).stem}_c.bin"
    return _link_objs(objs, elf, binp, base_addr, syms or {})


def _link_obj(obj, elf, binp, base_addr, syms):
    return _link_objs([obj], elf, binp, base_addr, syms)


def _link_objs(objs, elf, binp, base_addr, syms):
    ld_script = Path(elf).with_suffix(".ld")
    ld_script.write_text(
        f"SECTIONS {{\n"
        f"  . = {hex(base_addr)};\n"
        f"  .text {hex(base_addr)} : {{ *(.text*) }}\n"
        f"  .rodata : {{ *(.rodata*) }}\n"
        f"  .data : {{ *(.data*) *(.sdata*) }}\n"
        f"  .bss : {{ *(.bss*) *(.sbss*) *(COMMON) }}\n"
        f"  /DISCARD/ : {{ *(*) }}\n"
        f"}}\n"
    )
    ld_cmd = ["mipsel-linux-gnu-ld", "-EL", "-T", str(ld_script)]
    for k, v in syms.items():
        ld_cmd += ["--defsym", f"{k}={hex(v)}"]
    ld_cmd += ["-o", str(elf)] + [str(o) for o in objs]
    subprocess.run(ld_cmd, cwd=ROOT, check=True, capture_output=True)
    subprocess.run(["mipsel-linux-gnu-objcopy", "-O", "binary", str(elf), str(binp)], check=True, capture_output=True)
    nm = subprocess.check_output(["mipsel-linux-gnu-nm", "-n", str(elf)], text=True)
    sym_map = {}
    for line in nm.splitlines():
        parts = line.split()
        if len(parts) >= 3:
            sym_map[parts[2]] = int(parts[0], 16)
    return binp.read_bytes(), sym_map


def scan_cond_branches(binary, base_addr, start_addr=None, end_addr=None):
    """Return sorted PCs of all conditional branch instructions in [start_addr, end_addr)."""
    s_off = 0 if start_addr is None else (start_addr - base_addr)
    e_off = len(binary) if end_addr is None else min(len(binary), end_addr - base_addr)
    pcs = []
    for off in range(s_off, e_off - 3, 4):
        insn = struct.unpack_from("<I", binary, off)[0]
        op = (insn >> 26) & 0x3F
        rs = (insn >> 21) & 0x1F
        rt = (insn >> 16) & 0x1F
        if op in (0x04, 0x05) and rs != rt:
            pcs.append(base_addr + off)
        elif op in (0x01, 0x06, 0x07) and rs != 0:
            pcs.append(base_addr + off)
    return pcs


def summarize_coverage(label, binary, base_addr, trace, start_addr=None, end_addr=None):
    pcs = scan_cond_branches(binary, base_addr, start_addr, end_addr)
    total_edges = len(pcs) * 2
    if total_edges == 0:
        return f"{label}: no conditional branches (100.0%)"
    hit = 0
    missed = []
    ref_base = base_addr if start_addr is None else start_addr
    for pc in pcs:
        for taken in (True, False):
            if (pc, taken) in trace:
                hit += 1
            else:
                missed.append(f"+0x{pc - ref_base:X}:{'T' if taken else 'F'}")
    pct = 100.0 * hit / total_edges
    miss_s = f" missed=[{', '.join(missed)}]" if missed else ""
    return f"{label}: branches {hit}/{total_edges} ({pct:.1f}%){miss_s}"


def call_fn(mem, gte, entry, args=(), sp=0x801F0000, branch_trace=None):
    cpu = R3000(mem, gte, branch_trace=branch_trace)
    cpu.r[29] = sp
    cpu.r[31] = HALT_PC
    for i, a in enumerate(args):
        if i < 4:
            cpu.r[4 + i] = u32(a)
        else:
            mem.write32(sp + 16 + (i - 4) * 4, u32(a))
    cpu.run(entry)
    return cpu.r[2]


def random_gte(rng):
    g = GTE()
    # Reasonable rotation/light/color matrices and projection params
    for i in range(5):
        g.cr[i] = u32((rng.randint(-4096, 4096) & 0xFFFF) | ((rng.randint(-4096, 4096) & 0xFFFF) << 16))
    g.cr[5] = u32(rng.randint(-2000, 2000))
    g.cr[6] = u32(rng.randint(-2000, 2000))
    g.cr[7] = u32(rng.choice([rng.randint(-1500, 6000), rng.randint(200, 22000)]))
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
    trace = set()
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
            r1 = call_fn(m1, GTE(), a_sym["SysCdromGetPackPointer"], (pack, idx), branch_trace=trace)
            r2 = call_fn(m2, GTE(), c_sym["SysCdromGetPackPointer"], (pack, idx))
            assert r1 == r2, f"SysCdromGetPackPointer mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"

        # 2. SysCdromSetLzsExtract + SysCdromContinueLzsExtract (covers Suspend + LzsExtract)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            # Include multi-chunk streams (> 0x4800) on 2% of trials to hit all suspend/resume edges
            if t % 50 == 0:
                size = rng.randint(0x47FA, 0x4900) if (t % 100 == 0) else rng.randint(0x4900, 0x9600)
            else:
                size = rng.randint(8, 256)
            stream = make_random_lzss_stream(rng, size)
            src, dst = 0x80060000, 0x80090000
            m1.write_bytes(src, stream)
            m2.write_bytes(src, stream)
            call_fn(m1, GTE(), a_sym["SysCdromSetLzsExtract"], (src, dst), branch_trace=trace)
            call_fn(m2, GTE(), c_sym["SysCdromSetLzsExtract"], (src, dst))
            for step in range(20):
                r1 = call_fn(m1, GTE(), a_sym["SysCdromContinueLzsExtract"], branch_trace=trace)
                r2 = call_fn(m2, GTE(), c_sym["SysCdromContinueLzsExtract"])
                assert r1 == r2, f"LZSS({version}) return mismatch trial {t} step {step}: {r1} vs {r2}"
                if r1 == 0:
                    break
            else:
                raise AssertionError("LZSS did not terminate")
            out_n = 0x40000 if size > 0x4000 else 0x2000
            assert m1.read_bytes(dst, out_n) == m2.read_bytes(dst, out_n), f"LZSS({version}) output mismatch trial {t}"
        cov = summarize_coverage(f"lzss ({version})", a_bin, 0x80020000, trace, start_addr=a_sym["SysCdromGetPackPointer"])
    return f"lzss ({version}): 5 functions x {trials} trials OK | {cov}"


def verify_highway(trials, seed):
    rng = random.Random(seed)
    trace = set()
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
                r1 = call_fn(m1, g1, a_sym[fn], (args_addr,), branch_trace=trace)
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
                r1 = call_fn(m1, g1, a_sym[fn], (tri_addr, prim_addr, ot_addr), branch_trace=trace)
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
            call_fn(m1, g1, a_sym["HighwayProject3Points"], (pts_addr, scr_addr), branch_trace=trace)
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
            r1 = call_fn(m1, g1, a_sym["HighwayCopyQuadUVs"], (tbl_addr, uv_addr, 0, prim_addr), branch_trace=trace)
            r2 = call_fn(m2, g2, c_sym["HighwayCopyQuadUVs"], (tbl_addr, uv_addr, 0, prim_addr))
            assert r1 == r2, f"HighwayCopyQuadUVs ret mismatch trial {t}"
            assert m1.read_bytes(prim_addr, 40) == m2.read_bytes(prim_addr, 40), f"HighwayCopyQuadUVs prim mismatch trial {t}"
        cov = summarize_coverage("highway/project", a_bin, 0x80020000, trace)
    return f"highway/project: 8 functions x {trials} trials OK | {cov}"


def verify_jet(trials, seed):
    rng = random.Random(seed)
    trace = set()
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
            call_fn(m1, g1, a_sym["JetProjectBox"], (pts_addr, scr_addr), branch_trace=trace)
            call_fn(m2, g2, c_sym["JetProjectBox"], (pts_addr, scr_addr))
            assert m1.read_bytes(scr_addr, 32) == m2.read_bytes(scr_addr, 32), f"JetProjectBox mismatch trial {t}"

        # 2. JetProject3Points
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            pts_addr, scr_addr = 0x80060000, 0x80070000
            pts = struct.pack("<12h", *(rng.randint(-2000, 2000) for _ in range(12)))
            for m in (m1, m2):
                m.write_bytes(pts_addr, pts)
            call_fn(m1, g1, a_sym["JetProject3Points"], (pts_addr, scr_addr), branch_trace=trace)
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
                r1 = call_fn(m1, g1, a_sym[fn], (args_addr,), branch_trace=trace)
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
            r1 = call_fn(m1, g1, a_sym["JetDrawTriangle"], (tri_addr, prim_addr, ot_addr, tri_addr), branch_trace=trace)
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
            r1 = call_fn(m1, g1, a_sym["JetDrawTrackQuad"], (left_addr, prim_addr, ot_addr, right_addr), branch_trace=trace)
            r2 = call_fn(m2, g2, c_sym["JetDrawTrackQuad"], (left_addr, prim_addr, ot_addr, right_addr))
            assert r1 == r2, f"JetDrawTrackQuad ret mismatch trial {t}"
            if (r1 & 0xFFFFFF) != (prim_addr & 0xFFFFFF):
                assert m1.read_bytes(prim_addr, 40) == m2.read_bytes(prim_addr, 40), f"JetDrawTrackQuad prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 4098 * 4) == m2.read_bytes(ot_addr, 4098 * 4), f"JetDrawTrackQuad OT mismatch trial {t}"
        cov = summarize_coverage("jet/project", a_bin, 0x80020000, trace)
    return f"jet/project: 6 functions x {trials} trials OK | {cov}"


def verify_world(trials, seed):
    rng = random.Random(seed)
    trace = set()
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
            call_fn(m1, g1, a_sym["WorldTransformVertices"], (v_addr, dist), branch_trace=trace)
            call_fn(m2, g2, c_sym["WorldTransformVertices"], (v_addr, dist))
            assert m1.scratch == m2.scratch, f"WorldTransformVertices scratchpad mismatch trial {t}"

        # 2. WorldProjectVertices
        for t in range(trials):
            m1, m2, g1, g2 = setup()
            scr = struct.pack("<504h", *(rng.randint(-3000, 3000) for _ in range(504)))
            m1.scratch[: len(scr)] = scr
            m2.scratch[: len(scr)] = scr
            call_fn(m1, g1, a_sym["WorldProjectVertices"], branch_trace=trace)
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
            call_fn(m1, g1, a_sym["WorldDrawTriangles"], (tri_addr, end_addr, norm_addr, prim_addr), branch_trace=trace)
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
            r1 = call_fn(m1, g1, a_sym["WorldTriangleContains"], (tri_addr, pos_addr, h_addr), branch_trace=trace)
            r2 = call_fn(m2, g2, c_sym["WorldTriangleContains"], (tri_addr, pos_addr, h_addr))
            assert r1 == r2, f"WorldTriangleContains ret mismatch trial {t}: {r1} vs {r2}"
            assert m1.read32(h_addr) == m2.read32(h_addr), f"WorldTriangleContains height mismatch trial {t}: {s32(m1.read32(h_addr))} vs {s32(m2.read32(h_addr))}"
        cov = summarize_coverage("world/world_terrain_draw", a_bin, 0x80020000, trace)
    return f"world/world_terrain_draw: 4 functions x {trials} trials OK | {cov}"


def verify_main_misc(trials, seed):
    """Verify PREVIEWS/main/SysMemCopy and SysGetSpriteFrame."""
    rng = random.Random(seed)
    res = []
    # 1. SysMemCopy
    trace = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / "src/PREVIEWS/main/memcopy.s", td)
        c_bin, c_sym = compile_and_link(ROOT / "nonmatching/PREVIEWS/main/SysMemCopy.c", td)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            n = rng.choice([0, rng.randint(1, 15), 16, rng.randint(17, 96)])
            src, dst = 0x80060000, 0x80070000
            data = bytes(rng.randint(0, 255) for _ in range(max(n + 16, 32)))
            for m in (m1, m2):
                m.write_bytes(src, data)
            call_fn(m1, GTE(), a_sym["SysMemCopy"], (dst, src, n), branch_trace=trace)
            call_fn(m2, GTE(), c_sym["SysMemCopy"], (dst, src, n))
            assert m1.read_bytes(dst, n + 16) == m2.read_bytes(dst, n + 16), f"SysMemCopy mismatch trial {t} n={n}"
        res.append(f"PREVIEWS/main/SysMemCopy: {trials} trials OK | {summarize_coverage('SysMemCopy', a_bin, 0x80020000, trace)}")

    # 2. SysGetSpriteFrame
    trace = set()
    syms = {"g_SpriteFrameHeader": 0x80050000, "g_SpriteFrameParts": 0x80050004}
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / "src/PREVIEWS/main/spriteframe.s", td)
        c_bin, c_sym = compile_and_link(ROOT / "nonmatching/PREVIEWS/main/SysGetSpriteFrame.c", td, syms=syms)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            anim_addr = 0x80060000
            num_frames = rng.randint(1, 8)
            num_lists = rng.randint(1, 6)
            # Layout: header(4) + offsets[num_lists](4*nl) + frames[num_frames](8*nf) + partLists
            lists_off = 4 + 4 * num_lists + 8 * num_frames
            buf = bytearray(lists_off + num_lists * 16)
            struct.pack_into("<hh", buf, 0, num_frames, num_lists)
            for li in range(num_lists):
                p_off = lists_off + li * 16
                struct.pack_into("<I", buf, 4 + li * 4, p_off)
                struct.pack_into("<I", buf, p_off, rng.randint(0, 32))
            for fi in range(num_frames):
                struct.pack_into("<BBhhh", buf, 4 + 4 * num_lists + fi * 8, 0, rng.randint(1, 10), rng.randint(0, num_lists - 1), rng.randint(-50, 50), rng.randint(-50, 50))
            idx = rng.randint(0, num_frames - 1)
            for m in (m1, m2):
                m.write_bytes(anim_addr, buf)
            r1 = call_fn(m1, GTE(), a_sym["SysGetSpriteFrame"], (anim_addr, idx), branch_trace=trace)
            r2 = call_fn(m2, GTE(), c_sym["SysGetSpriteFrame"], (anim_addr, idx))
            assert r1 == r2, f"SysGetSpriteFrame ret mismatch trial {t}"
            assert m1.read32(a_sym["g_SpriteFrameHeader"]) == m2.read32(0x80050000), f"SysGetSpriteFrame header mismatch trial {t}"
            assert m1.read32(a_sym["g_SpriteFrameParts"]) == m2.read32(0x80050004), f"SysGetSpriteFrame parts mismatch trial {t}"
        res.append(f"PREVIEWS/main/SysGetSpriteFrame: {trials} trials OK | {summarize_coverage('SysGetSpriteFrame', a_bin, 0x80020000, trace, start_addr=a_sym['SysGetSpriteFrame'])}")
    return "\n".join(res)


def verify_battle_flips(trials, seed, version="PREVIEWS"):
    rng = random.Random(seed)
    base = 0x800D2E4C if version == "PREVIEWS" else 0x800B4230
    trace = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / overlay_sources(version, "battle") / "battle_draw.s", td, base_addr=base)
        for fn in ("BattleModelFlipR11R21R31", "BattleModelFlipR12R22R32", "BattleModelFlipR13R23R33"):
            c_bin, c_sym = compile_and_link(ROOT / f"nonmatching/{version}/battle/{fn}.c", td, version=version)
            for t in range(trials):
                m1, m2 = PSXMemory(), PSXMemory()
                m1.write_bytes(base, a_bin)
                m2.write_bytes(0x80020000, c_bin)
                g1 = random_gte(rng)
                # Force zero halves ~25% of trials to hit both sides of (packed & 0xFFFF)
                for i in range(5):
                    lo = 0 if rng.random() < 0.25 else rng.randint(-4096, 4096)
                    hi = 0 if rng.random() < 0.25 else rng.randint(-4096, 4096)
                    g1.cr[i] = u32((lo & 0xFFFF) | ((hi & 0xFFFF) << 16))
                g2 = clone_gte(g1)
                call_fn(m1, g1, a_sym[fn], branch_trace=trace)
                call_fn(m2, g2, c_sym[fn])
                assert g1.cr[:5] == g2.cr[:5], f"{version}/{fn} CR mismatch trial {t}"
        s_addr = a_sym["BattleModelFlipR11R21R31"]
        e_addr = a_sym["BattleModelAddTexturePage"]
        cov = summarize_coverage(f"{version}/battle_flips", a_bin, base, trace, start_addr=s_addr, end_addr=e_addr)
    return f"{version}/battle/FlipR11..R33: 3 functions x {trials} trials OK | {cov}"


def verify_battle_sprites(trials, seed, version="PREVIEWS"):
    rng = random.Random(seed)
    res = []
    # 1. BattleEffectSpriteAdd
    trace = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / overlay_sources(version, "battle") / "battle_sprite.s", td)
        c_bin, c_sym = compile_and_link(ROOT / f"nonmatching/{version}/battle/BattleEffectSpriteAdd.c", td, version=version)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            # Bias trz around 0..16000 so behind/far/near/clip all hit
            g.cr[7] = u32(rng.choice([rng.randint(-500, 100), rng.randint(100, 4000), rng.randint(4000, 20000)]))
            g1, g2 = clone_gte(g), clone_gte(g)
            desc_addr, ot_addr, prim_addr = 0x80060000, 0x80080000, 0x80070000
            desc = struct.pack("<4I", rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF))
            depth = rng.randint(0, 12)
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
            for m in (m1, m2):
                m.write_bytes(desc_addr, desc)
                m.write_bytes(ot_addr, ot_init)
            r1 = call_fn(m1, g1, a_sym["BattleEffectSpriteAdd"], (desc_addr, ot_addr, depth, prim_addr), branch_trace=trace)
            r2 = call_fn(m2, g2, c_sym["BattleEffectSpriteAdd"], (desc_addr, ot_addr, depth, prim_addr))
            assert r1 == r2, f"{version}/BattleEffectSpriteAdd ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
            if r1 != prim_addr:
                assert m1.read_bytes(prim_addr, 40) == m2.read_bytes(prim_addr, 40), f"{version}/BattleEffectSpriteAdd prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"{version}/BattleEffectSpriteAdd OT mismatch trial {t}"
        res.append(f"{version}/battle/BattleEffectSpriteAdd: {trials} trials OK | {summarize_coverage(f'{version}/BattleEffectSpriteAdd', a_bin, 0x80020000, trace)}")

    # 2. BattleSpriteAnimAdd
    trace = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / overlay_sources(version, "battle") / "battle_sprite_anim.s", td)
        c_bin, c_sym = compile_and_link(ROOT / f"nonmatching/{version}/battle/BattleSpriteAnimAdd.c", td, version=version)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(0x80020000, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            g.cr[7] = u32(rng.choice([rng.randint(-500, 100), rng.randint(100, 4000), rng.randint(4000, 20000)]))
            g1, g2 = clone_gte(g), clone_gte(g)
            frames_addr, desc_addr, ot_addr, prim_addr = 0x80060000, 0x80064000, 0x80080000, 0x80070000
            nframes = rng.randint(1, 4)
            fidx = rng.randint(0, nframes - 1)
            fbuf = bytearray(8)
            for _ in range(nframes):
                nspr = rng.randint(0, 3)
                fbuf += struct.pack("<hh", 0, nspr)
                for _ in range(nspr):
                    flags = rng.choice([0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, rng.randint(0, 0xFFFF)])
                    fbuf += struct.pack("<5I", flags, rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF), rng.randint(0, 0xFFFFFFFF))
            frame_field = fidx | (0x8000 if rng.random() < 0.5 else 0)
            desc = struct.pack("<IIHH", frames_addr, rng.randint(0, 0xFFFFFFFF), frame_field, rng.randint(0, 0xFFFF))
            depth = rng.randint(0, 12)
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
            for m in (m1, m2):
                m.write_bytes(frames_addr, fbuf)
                m.write_bytes(desc_addr, desc)
                m.write_bytes(ot_addr, ot_init)
            r1 = call_fn(m1, g1, a_sym["BattleSpriteAnimAdd"], (desc_addr, ot_addr, depth, prim_addr), branch_trace=trace)
            r2 = call_fn(m2, g2, c_sym["BattleSpriteAnimAdd"], (desc_addr, ot_addr, depth, prim_addr))
            assert r1 == r2, f"{version}/BattleSpriteAnimAdd ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
            drawn = r1 - prim_addr
            if drawn > 0:
                assert m1.read_bytes(prim_addr, drawn) == m2.read_bytes(prim_addr, drawn), f"{version}/BattleSpriteAnimAdd prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"{version}/BattleSpriteAnimAdd OT mismatch trial {t}"
        res.append(f"{version}/battle/BattleSpriteAnimAdd: {trials} trials OK | {summarize_coverage(f'{version}/BattleSpriteAnimAdd', a_bin, 0x80020000, trace)}")
    return "\n".join(res)


def _make_battle_model(rng, with_offsets=False, sampler_legacy=False):
    """Build a valid BattleModel binary with 12 vertices and 4 face lists (FT3, FT4, F3, F4)."""
    nv = 12
    vtx = bytearray()
    for _ in range(nv):
        vtx += struct.pack("<4h", rng.randint(-1200, 1200), rng.randint(-1200, 1200), rng.randint(-1200, 1200), 0)
    faces = bytearray()
    # 1. Textured tris (0x10 bytes each)
    n_ft3 = rng.choice([0, rng.randint(1, 3)])
    faces += struct.pack("<hh", n_ft3, rng.randint(0, 0x1FF))
    for _ in range(n_ft3):
        i0, i1, i2 = rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1)
        faces += struct.pack("<3h5H", i0 * 8, i1 * 8, i2 * 8, rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF))
    # 2. Textured quads (0x14 bytes each)
    n_ft4 = rng.choice([0, rng.randint(1, 3)])
    faces += struct.pack("<hh", n_ft4, 0)
    for _ in range(n_ft4):
        i0, i1, i2, i3 = rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1)
        faces += struct.pack("<4h6H", i0 * 8, i1 * 8, i2 * 8, i3 * 8, rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF), rng.randint(0, 0xFFFF))
    # 3. Shaded tris (POLY_G3: 0x14 bytes each: 4xh + 3xI colors)
    n_f3 = rng.choice([0, rng.randint(1, 3)])
    if sampler_legacy:
        faces += struct.pack("<I", n_f3)
    else:
        faces += struct.pack("<hh", n_f3, 0)
    for _ in range(n_f3):
        i0, i1, i2 = rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1)
        faces += struct.pack("<4h3I", i0 * 8, i1 * 8, i2 * 8, 0, rng.randint(0, 0xFFFFFF), rng.randint(0, 0xFFFFFF), rng.randint(0, 0xFFFFFF))
    # 4. Shaded quads (POLY_G4: 0x18 bytes each: 4xh + 4xI colors)
    n_f4 = rng.choice([0, rng.randint(1, 3)])
    faces += struct.pack("<I", n_f4)
    for _ in range(n_f4):
        i0, i1, i2, i3 = rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1), rng.randint(0, nv - 1)
        faces += struct.pack("<4h4I", i0 * 8, i1 * 8, i2 * 8, i3 * 8, rng.randint(0, 0xFFFFFF), rng.randint(0, 0xFFFFFF), rng.randint(0, 0xFFFFFF), rng.randint(0, 0xFFFFFF))

    model = struct.pack("<I", len(vtx)) + bytes(vtx) + bytes(faces)
    n_total = n_ft3 + n_ft4 + n_f3 + n_f4
    offs = b"".join(struct.pack("<4h", rng.randint(-400, 400), rng.randint(-400, 400), rng.randint(-400, 400), 0) for _ in range(max(n_total, 1))) if with_offsets else b""
    return model, offs


def verify_battle_models(trials, seed, version="PREVIEWS"):
    rng = random.Random(seed)
    res = []
    flips = [
        ROOT / f"nonmatching/{version}/battle/BattleModelFlipR11R21R31.c",
        ROOT / f"nonmatching/{version}/battle/BattleModelFlipR12R22R32.c",
        ROOT / f"nonmatching/{version}/battle/BattleModelFlipR13R23R33.c",
    ]
    # 1. battle_draw.s (PREVIEWS: BattleModelAddPrims; SAMPLER: BattleSceneModelAddPrims)
    name = "BattleModelAddPrims" if version == "PREVIEWS" else "BattleSceneModelAddPrims"
    base = 0x800D2E4C if version == "PREVIEWS" else 0x800B4230
    trace = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / overlay_sources(version, "battle") / "battle_draw.s", td, base_addr=base)
        c_syms = {"g_BattleTrianglesTested": a_sym["g_BattleTrianglesTested"]} if version == "PREVIEWS" else {}
        c_bin, c_sym = compile_and_link_many([ROOT / f"nonmatching/{version}/battle/{name}.c"] + flips, td, version=version, base_addr=0x80020000, syms=c_syms)
        for t in range(trials):
            m1, m2 = PSXMemory(), PSXMemory()
            m1.write_bytes(base, a_bin)
            m2.write_bytes(0x80020000, c_bin)
            g = random_gte(rng)
            # Mix close/behind/off-screen/on-screen/far to hit all 4 clip edges, FLAG, and OTZ bounds
            mode = t % 8
            if mode == 0:
                g.cr[5], g.cr[6], g.cr[7] = u32(-4500), u32(0), u32(1000)
            elif mode == 1:
                g.cr[5], g.cr[6], g.cr[7] = u32(4500), u32(0), u32(1000)
            elif mode == 2:
                g.cr[5], g.cr[6], g.cr[7] = u32(0), u32(-4500), u32(1000)
            elif mode == 3:
                g.cr[5], g.cr[6], g.cr[7] = u32(0), u32(4500), u32(1000)
            else:
                g.cr[5] = u32(rng.choice([0, rng.randint(-1500, 1500), -3000, 3000]))
                g.cr[6] = u32(rng.choice([0, rng.randint(-1500, 1500), -3000, 3000]))
                g.cr[7] = u32(rng.choice([rng.randint(-400, 200), rng.randint(300, 3000), rng.randint(12000, 30000)]))
            g1, g2 = clone_gte(g), clone_gte(g)
            model, _ = _make_battle_model(rng, with_offsets=False, sampler_legacy=(version == "SAMPLER"))
            model_addr, desc_addr, prim_addr, ot_addr = 0x80060000, 0x80064000, 0x80070000, 0x80080000
            flags = rng.choice([0, 1, 2, 4, 7, 8, 0x20, 0x40, 0x80, 0x100, 0x200, 0x220, 0x2E8, rng.randint(0, 0x3FF)])
            depth = rng.choice([0, 1, 2, 4, 8, 12, 13, 14])
            ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
            for m in (m1, m2):
                m.write_bytes(model_addr, model)
                m.write_bytes(ot_addr, ot_init)
            if version == "PREVIEWS":
                desc = struct.pack("<IiHHHH", model_addr, flags, rng.randint(0, 0xFFFF), rng.randint(0, 0xFF), rng.randint(0, 0x1FF), rng.randint(0, 0xFFFF))
                for m in (m1, m2):
                    m.write_bytes(desc_addr, desc)
                    m.write32(a_sym["g_BattleTrianglesTested"], 0)
                r1 = call_fn(m1, g1, a_sym[name], (desc_addr, ot_addr, depth, prim_addr), branch_trace=trace)
                r2 = call_fn(m2, g2, c_sym[name], (desc_addr, ot_addr, depth, prim_addr))
                assert m1.read32(a_sym["g_BattleTrianglesTested"]) == m2.read32(a_sym["g_BattleTrianglesTested"]), f"PREVIEWS stats mismatch trial {t}"
            else:
                seen_addr, drawn_addr = 0x80064100, 0x80064104
                fog = rng.choice([0, rng.randint(1, 0x1000)])
                clut_add = rng.randint(0, 0xFFFF)
                args = (model_addr, ot_addr, depth, prim_addr, flags, fog, clut_add, seen_addr, drawn_addr)
                r1 = call_fn(m1, g1, a_sym[name], args, branch_trace=trace)
                r2 = call_fn(m2, g2, c_sym[name], args)
                assert m1.read32(seen_addr) == m2.read32(seen_addr) and m1.read32(drawn_addr) == m2.read32(drawn_addr), f"SAMPLER seen/drawn mismatch trial {t}"
            assert r1 == r2, f"{version}/{name} ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
            drawn = r1 - prim_addr
            if drawn > 0:
                assert m1.read_bytes(prim_addr, drawn) == m2.read_bytes(prim_addr, drawn), f"{version}/{name} prim mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"{version}/{name} OT mismatch trial {t}"
        e_addr = a_sym["BattleModelFlipR11R21R31"]
        res.append(f"{version}/battle/{name}(+Clip): {trials} trials OK | {summarize_coverage(f'{version}/{name}', a_bin, base, trace, start_addr=base, end_addr=e_addr)}")

    # 2. battle_draw2.s (PREVIEWS: BattleModelAddPrimsMoved; SAMPLER: BattleModelAddPrims + BattleModelAddPrimsMoved)
    base2 = 0x800D81B4 if version == "PREVIEWS" else 0x800B92D0
    trace2 = set()
    with tempfile.TemporaryDirectory() as td:
        a_bin, a_sym = assemble_and_link(ROOT / overlay_sources(version, "battle") / "battle_draw2.s", td, base_addr=base2)
        fn_list = [("BattleModelAddPrimsMoved", True)] if version == "PREVIEWS" else [("BattleModelAddPrims", False), ("BattleModelAddPrimsMoved", True)]
        for fn, with_offs in fn_list:
            c_bin, c_sym = compile_and_link(ROOT / f"nonmatching/{version}/battle/{fn}.c", td, version=version, base_addr=0x80020000)
            for t in range(trials):
                m1, m2 = PSXMemory(), PSXMemory()
                m1.write_bytes(base2, a_bin)
                m2.write_bytes(0x80020000, c_bin)
                g = random_gte(rng)
                mode = t % 8
                if mode == 0:
                    g.cr[5], g.cr[6], g.cr[7] = u32(-4500), u32(0), u32(1000)
                elif mode == 1:
                    g.cr[5], g.cr[6], g.cr[7] = u32(4500), u32(0), u32(1000)
                elif mode == 2:
                    g.cr[5], g.cr[6], g.cr[7] = u32(0), u32(-4500), u32(1000)
                elif mode == 3:
                    g.cr[5], g.cr[6], g.cr[7] = u32(0), u32(4500), u32(1000)
                else:
                    g.cr[5] = u32(rng.choice([0, rng.randint(-1500, 1500), -3000, 3000]))
                    g.cr[6] = u32(rng.choice([0, rng.randint(-1500, 1500), -3000, 3000]))
                    g.cr[7] = u32(rng.choice([rng.randint(-400, 200), rng.randint(300, 3000), rng.randint(12000, 30000)]))
                g1, g2 = clone_gte(g), clone_gte(g)
                model, offs = _make_battle_model(rng, with_offsets=with_offs)
                model_addr, offs_addr, desc_addr, prim_addr, ot_addr = 0x80060000, 0x80063000, 0x80064000, 0x80070000, 0x80080000
                flags = rng.choice([0, 8, 0x20, 0x40, 0x80, 0x100, 0x200, 0x220, 0x2E8, rng.randint(0, 0x3FF)])
                depth = rng.choice([0, 1, 2, 4, 8, 12, 13, 14])
                if with_offs:
                    desc = struct.pack("<IiHHHHI", model_addr, flags, rng.randint(0, 0xFFFF), rng.randint(0, 0xFF), rng.randint(0, 0x1FF), rng.randint(0, 0xFFFF), offs_addr)
                else:
                    desc = struct.pack("<IiHHHH", model_addr, flags, rng.randint(0, 0xFFFF), rng.randint(0, 0xFF), rng.randint(0, 0x1FF), rng.randint(0, 0xFFFF))
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
                for m in (m1, m2):
                    m.write_bytes(model_addr, model)
                    if with_offs:
                        m.write_bytes(offs_addr, offs)
                    m.write_bytes(desc_addr, desc)
                    m.write_bytes(ot_addr, ot_init)
                r1 = call_fn(m1, g1, a_sym[fn], (desc_addr, ot_addr, depth, prim_addr), branch_trace=trace2)
                r2 = call_fn(m2, g2, c_sym[fn], (desc_addr, ot_addr, depth, prim_addr))
                assert r1 == r2, f"{version}/{fn} ret mismatch trial {t}: 0x{r1:X} vs 0x{r2:X}"
                drawn = r1 - prim_addr
                if drawn > 0:
                    assert m1.read_bytes(prim_addr, drawn) == m2.read_bytes(prim_addr, drawn), f"{version}/{fn} prim mismatch trial {t}"
                    assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"{version}/{fn} OT mismatch trial {t}"
        res.append(f"{version}/battle/battle_draw2(+Clip): {len(fn_list)} fn(s) x {trials} trials OK | {summarize_coverage(f'{version}/battle_draw2', a_bin, base2, trace2)}")
    return "\n".join(res)


def field_animation(rng, bones, frames, data_address):
    """Build the PREVIEWS eight-byte bone tracks and their three value tables."""
    # The first word precedes the tracks. Each track stores flags followed by
    # three rotations, three translation indices and a pad byte.
    tracks = bytearray(4)
    for _ in range(bones):
        flags = rng.randrange(8) | (rng.randrange(8) << 4)
        angles = [rng.randrange(3 if flags & (1 << axis) else 256) for axis in range(3)]
        translations = [rng.randrange(3) if flags & (0x10 << axis) else rng.choice((0, 1, 2, 0xFF))
                        for axis in range(3)]
        tracks.extend((flags, *angles, *translations, 0))

    # Animated channels are indexed by track * frameCount + frame. Static
    # translations are halfwords, and a static angle is already in its track.
    animated = len(tracks)
    for _ in range(3 * frames):
        tracks.extend(struct.pack("<h", rng.randint(-512, 512)))
    fixed = len(tracks)
    tracks.extend(struct.pack("<3h", *(rng.randint(-512, 512) for _ in range(3))))
    rotation = len(tracks)
    tracks.extend(rng.randrange(256) for _ in range(3 * frames))
    header = struct.pack("<HBBBBHHHI", frames, bones, 3, 3, 3, animated, fixed, rotation, data_address)
    return header, tracks


def verify_field(trials, seed, version="PREVIEWS"):
    rng = random.Random(seed)
    res = []
    if version == "PREVIEWS":
        base = 0x800ADC5C
        syms = {
            "g_FieldCurrentRenderData": 0x80050000,
            "g_KawaiBufferIndex": 0x80050004,
            "g_FieldSinCosTable": 0x80054000,
        }
        trace = set()
        with tempfile.TemporaryDirectory() as td:
            a_bin, a_sym = assemble_and_link(ROOT / "src/common/field/field_model_draw.s", td, base_addr=base, syms=syms)
            c_bin, c_sym = compile_and_link_many(
                [
                    ROOT / "nonmatching/PREVIEWS/field/KawaiDrawModel.c",
                    ROOT / "nonmatching/PREVIEWS/field/KawaiDrawPart.c",
                    ROOT / "nonmatching/PREVIEWS/field/KawaiBuildBoneMatrices.c",
                ],
                td, version="PREVIEWS", base_addr=0x80020000, syms=syms,
            )

            # 1. KawaiDrawModel + KawaiDrawPart
            for t in range(trials):
                m1, m2 = PSXMemory(), PSXMemory()
                m1.write_bytes(base, a_bin)
                m2.write_bytes(0x80020000, c_bin)
                g = random_gte(rng)
                g.cr[7] = u32(rng.randint(300, 8000))
                g1, g2 = clone_gte(g), clone_gte(g)

                model_addr, mdata_addr, mats_addr, pkt_addr, render_addr, ot_addr = 0x80060000, 0x80061000, 0x80065000, 0x80070000, 0x80066000, 0x80080000
                visible = 0 if t % 20 == 0 else 1
                parent_id = -1 if t % 3 == 0 else 0
                nparts = rng.randint(0, 3)
                # Build matrices (bone 0..3)
                mats = bytearray()
                for _ in range(4):
                    mats += struct.pack("<9hh3i", *(rng.randint(-4096, 4096) for _ in range(9)), 0, rng.randint(-500, 500), rng.randint(-500, 500), rng.choice([rng.randint(-400, 100), rng.randint(500, 4000), rng.randint(15000, 35000)]))
                # Build modelData: parts[nparts] at offset 0, followed by per-part vertex/poly data
                parts_size = nparts * 0x20
                data_cur = parts_size
                mdata = bytearray(0x2000)
                pkt_off = 0
                for pi in range(nparts):
                    pvis = 0 if rng.random() < 0.15 else 1
                    bone = rng.randint(0, 3)
                    vcount = rng.choice([0, 1, 2, 3, rng.randint(4, 9)])
                    c_gt4 = rng.choice([0, 1, 2]) if vcount >= 4 else 0
                    c_gt3 = rng.choice([0, 1, 2]) if vcount >= 3 else 0
                    c_ft4 = rng.choice([0, 1, 2]) if vcount >= 4 else 0
                    c_ft3 = rng.choice([0, 1, 2]) if vcount >= 3 else 0
                    c_f3 = rng.choice([0, 1, 2]) if vcount >= 3 else 0
                    c_f4 = rng.choice([0, 1, 2]) if vcount >= 4 else 0
                    c_g3 = rng.choice([0, 1, 2]) if vcount >= 3 else 0
                    c_g4 = rng.choice([0, 1, 2]) if vcount >= 4 else 0
                    counts0 = c_gt4 | (c_gt3 << 8) | (c_ft4 << 16) | (c_ft3 << 24)
                    counts1 = c_f3 | (c_f4 << 8) | (c_g3 << 16) | (c_g4 << 24)
                    part_data_addr = mdata_addr + data_cur
                    # Vertices: vcount * 8 bytes
                    for _ in range(vcount):
                        struct.pack_into("<4h", mdata, data_cur, rng.randint(-600, 600), rng.randint(-600, 600), rng.randint(-600, 600), 0)
                        data_cur += 8
                    # Poly index words (4 bytes each, 1 byte per vertex index)
                    for cnt in (c_gt4, c_gt3, c_ft4, c_ft3, c_f3, c_f4, c_g3, c_g4):
                        for _ in range(cnt):
                            idxs = [rng.randint(0, max(vcount - 1, 0)) for _ in range(4)]
                            struct.pack_into("<4B", mdata, data_cur, *idxs)
                            data_cur += 4
                    pkt_size = (c_gt4 * 52 + c_gt3 * 40 + c_ft4 * 40 + c_ft3 * 32 + c_f3 * 16 + c_f4 * 20 + c_g3 * 28 + c_g4 * 36)
                    p_addr = pkt_addr + pkt_off
                    pkt_off += pkt_size * 2 + 16
                    struct.pack_into("<BBBBII10sHII", mdata, pi * 0x20, pvis, bone, vcount, 0, counts0, counts1, b"\x00" * 10, pkt_size, part_data_addr, p_addr)

                info = visible | ((parent_id & 0xFF) << 8) | (4 << 16) | (nparts << 24)
                model_hdr = struct.pack("<I20sHHII", info, b"\x00" * 20, 0, 0, mdata_addr, mats_addr)
                buf_idx = rng.randint(0, 1)
                render_data = struct.pack("<2I", ot_addr, 0)
                pkts_init = b"".join(struct.pack("<I", 0x06000000) for _ in range((pkt_off + 4) // 4))
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
                for m in (m1, m2):
                    m.write_bytes(model_addr, model_hdr)
                    m.write_bytes(mdata_addr, mdata[:data_cur])
                    m.write_bytes(mats_addr, mats)
                    m.write_bytes(pkt_addr, pkts_init)
                    m.write_bytes(render_addr, render_data)
                    m.write_bytes(ot_addr, ot_init)
                    m.write32(0x80050000, render_addr)
                    m.write8(0x80050004, buf_idx)
                call_fn(m1, g1, a_sym["KawaiDrawModel"], (model_addr,), branch_trace=trace)
                call_fn(m2, g2, c_sym["KawaiDrawModel"], (model_addr,))
                assert m1.read_bytes(pkt_addr, pkt_off) == m2.read_bytes(pkt_addr, pkt_off), f"PREVIEWS FieldModelPrepare/Add pkt mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"PREVIEWS FieldModelPrepare/Add OT mismatch trial {t}"

            # 2. KawaiBuildBoneMatrices
            table = ROOT / "src/common/field/field_kawai_sin_cos.inc"
            sincos = bytearray()
            for line in table.read_text().splitlines():
                if line.strip().startswith("{"):
                    # At the two quarter turns the C initializer omits the zero cosine.
                    sine, _, cosine = line.strip().strip("{},").partition(",")
                    sincos.extend(struct.pack("<hh", int(sine), int(cosine or 0)))
            assert len(sincos) == 256 * 4
            for t in range(trials):
                m1, m2 = PSXMemory(), PSXMemory()
                m1.write_bytes(base, a_bin)
                m2.write_bytes(0x80020000, c_bin)
                g1, g2 = random_gte(rng), random_gte(rng)
                g2 = clone_gte(g1)
                model_addr, cam_addr, mdata_addr, anim_data_addr, mats_addr = 0x80060000, 0x80060100, 0x80061000, 0x80062000, 0x80065000
                visible = 0 if t % 20 == 0 else 1
                nbones = rng.choice([0, rng.randint(1, 4)])
                nframes = rng.randint(2, 6)
                frame = rng.randint(0, nframes - 1)
                # Build modelData: bones[nbones] (4B each) + anim at offset 0x20
                mdata = bytearray(0x80)
                for bi in range(nbones):
                    length = rng.randint(-400, 400)
                    parent = -1 if bi == 0 else rng.randint(-1, bi - 1)
                    has_part = rng.randint(0, 1)
                    struct.pack_into("<hbb", mdata, bi * 4, length, parent, has_part)
                animation, adata = field_animation(rng, nbones, nframes, anim_data_addr)
                mdata[0x20:0x30] = animation
                cam = struct.pack("<9hh3i", *(rng.randint(-4096, 4096) for _ in range(9)), 0, rng.randint(-500, 500), rng.randint(-500, 500), rng.randint(500, 4000))
                model_hdr = struct.pack("<BBBBBBBB3iBBhHHII", visible, 0, nbones, nbones, 1, rng.randint(0, 255), rng.randint(0, 255), rng.randint(0, 255), rng.randint(-500, 500), rng.randint(-500, 500), rng.randint(-500, 500), 0, 0, 0x1000, 0, 0x20, mdata_addr, mats_addr)
                scr_flags = rng.randint(0, 3)
                for m in (m1, m2):
                    m.write_bytes(0x80054000, sincos)
                    m.write_bytes(model_addr, model_hdr)
                    m.write_bytes(cam_addr, cam)
                    m.write_bytes(mdata_addr, mdata)
                    m.write_bytes(anim_data_addr, adata)
                    m.write32(0x1F800000, scr_flags)
                call_fn(m1, g1, a_sym["KawaiBuildBoneMatrices"], (model_addr, cam_addr, 0, frame), branch_trace=trace)
                call_fn(m2, g2, c_sym["KawaiBuildBoneMatrices"], (model_addr, cam_addr, 0, frame))
                # The renderer also computes matrices for bones without geometry.
                size = (1 + nbones) * 32
                assert m1.read_bytes(0x1F800020, size) == m2.read_bytes(0x1F800020, size), (
                    f"PREVIEWS KawaiBuildBoneMatrices scratch mismatch trial {t}")
                assert m1.read_bytes(mats_addr, max(nbones, 1) * 32) == m2.read_bytes(mats_addr, max(nbones, 1) * 32), f"PREVIEWS KawaiBuildBoneMatrices mats mismatch trial {t}"
            res.append(f"PREVIEWS/field/field_model_draw: 3 functions x {trials} trials OK | {summarize_coverage('PREVIEWS/field_model_draw', a_bin, base, trace)}")
    else:
        base = 0x800A6880
        syms = {"g_KawaiState": 0x80050000, "D_800B98B8": 0x80050050}
        trace = set()
        with tempfile.TemporaryDirectory() as td:
            a_bin, a_sym = assemble_and_link(ROOT / "src/SAMPLER/overlays/field/field_model_draw.s", td, base_addr=base, syms=syms)
            c_bin, c_sym = compile_and_link_many(
                [
                    ROOT / "nonmatching/SAMPLER/field/KawaiDrawModel.c",
                    ROOT / "nonmatching/SAMPLER/field/KawaiDrawPart.c",
                ],
                td, version="SAMPLER", base_addr=0x80020000, syms=syms,
            )
            for t in range(trials):
                m1, m2 = PSXMemory(), PSXMemory()
                m1.write_bytes(base, a_bin)
                m2.write_bytes(0x80020000, c_bin)
                g = random_gte(rng)
                g.cr[7] = u32(rng.randint(300, 8000))
                g1, g2 = clone_gte(g), clone_gte(g)
                model_addr, parts_addr, mats_addr, data_addr, pkt_addr, render_addr, ot_addr = 0x80060000, 0x80061000, 0x80065000, 0x80062000, 0x80070000, 0x80066000, 0x80080000
                active = 0 if t % 20 == 0 else 1
                parent_id = -1 if t % 3 == 0 else 0
                nparts = rng.randint(0, 3)
                mats = b"".join(struct.pack("<9hh3i", *(rng.randint(-4096, 4096) for _ in range(9)), 0, rng.randint(-500, 500), rng.randint(-500, 500), rng.choice([rng.randint(-400, 100), rng.randint(500, 4000), rng.randint(15000, 35000)])) for _ in range(4))
                parts = bytearray(nparts * 0x44)
                dcur = 0
                dbuf = bytearray(0x2000)
                pkt_off = 0
                for pi in range(nparts):
                    pvis = 0 if rng.random() < 0.15 else 1
                    bone = rng.randint(0, 3)
                    vcount = rng.choice([0, 1, 2, 3, rng.randint(4, 9)])
                    v_addr = data_addr + dcur
                    for _ in range(vcount):
                        struct.pack_into("<4h", dbuf, dcur, rng.randint(-600, 600), rng.randint(-600, 600), rng.randint(-600, 600), 0)
                        dcur += 8
                    counts = [rng.choice([0, 1, 2]) if vcount >= (4 if k >= 4 else 3) else 0 for k in range(8)]
                    p_addrs = []
                    for cnt in counts:
                        p_addrs.append(data_addr + dcur)
                        for _ in range(cnt):
                            idxs = [rng.randint(0, max(vcount - 1, 0)) for _ in range(4)]
                            struct.pack_into("<4B", dbuf, dcur, *idxs)
                            dcur += 4
                    pkt_size = counts[0]*16 + counts[1]*28 + counts[2]*32 + counts[3]*40 + counts[4]*20 + counts[5]*36 + counts[6]*40 + counts[7]*52 + 16
                    pkt0 = pkt_addr + pkt_off
                    pkt1 = pkt0 + pkt_size
                    pkt_off += pkt_size * 2
                    # Part: u16 vertCount; u16 numF3,numG3,numFT3,numGT3,numF4,numG4,numFT4,numGT4; s16 bone; u16 visible; u8 pad[2]; u8* verts; 8*u32* polys; u8* packets[2]
                    struct.pack_into("<9HhhH11I", parts, pi * 0x44, vcount, *counts, bone, pvis, 0, v_addr, *p_addrs, pkt0, pkt1)
                model_hdr = struct.pack("<HhH26sII", active, parent_id, nparts, b"\x00" * 26, parts_addr, mats_addr)
                buf_idx = rng.randint(0, 1)
                render_data = struct.pack("<2I", ot_addr, 0)
                pkts_init = b"".join(struct.pack("<I", 0x06000000) for _ in range((pkt_off + 4) // 4))
                ot_init = b"".join(struct.pack("<I", 0x00FFFFFF) for _ in range(0x1002))
                for m in (m1, m2):
                    m.write_bytes(model_addr, model_hdr)
                    m.write_bytes(parts_addr, parts)
                    m.write_bytes(mats_addr, mats)
                    m.write_bytes(data_addr, dbuf[:dcur])
                    m.write_bytes(pkt_addr, pkts_init)
                    m.write_bytes(render_addr, render_data)
                    m.write_bytes(ot_addr, ot_init)
                    m.write8(0x80050000, buf_idx)
                    m.write32(0x80050050, render_addr)
                call_fn(m1, g1, a_sym["KawaiDrawModel"], (model_addr,), branch_trace=trace)
                call_fn(m2, g2, c_sym["KawaiDrawModel"], (model_addr,))
                assert m1.read_bytes(pkt_addr, pkt_off) == m2.read_bytes(pkt_addr, pkt_off), f"SAMPLER FieldModelPrepare/Add pkt mismatch trial {t}"
                assert m1.read_bytes(ot_addr, 0x1002 * 4) == m2.read_bytes(ot_addr, 0x1002 * 4), f"SAMPLER FieldModelPrepare/Add OT mismatch trial {t}"
            res.append(f"SAMPLER/field/field_model_draw: 2 functions x {trials} trials OK | {summarize_coverage('SAMPLER/field_model_draw', a_bin, base, trace)}")
    return "\n".join(res)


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
        lambda: verify_main_misc(args.trials, args.seed + 5),
        lambda: verify_battle_flips(args.trials, args.seed + 6, "PREVIEWS"),
        lambda: verify_battle_flips(args.trials, args.seed + 7, "SAMPLER"),
        lambda: verify_battle_sprites(args.trials, args.seed + 8, "PREVIEWS"),
        lambda: verify_battle_sprites(args.trials, args.seed + 9, "SAMPLER"),
        lambda: verify_battle_models(args.trials, args.seed + 10, "PREVIEWS"),
        lambda: verify_battle_models(args.trials, args.seed + 11, "SAMPLER"),
        lambda: verify_field(args.trials, args.seed + 12, "PREVIEWS"),
        lambda: verify_field(args.trials, args.seed + 13, "SAMPLER"),
    ):
        print(fn(), flush=True)


if __name__ == "__main__":
    main()
