#ifndef NONMATCHING_SUBMAR_LOADS_H
#define NONMATCHING_SUBMAR_LOADS_H

// Loads of halfwords in inline assembly, for SubDrawSeaFloor (sea_draw.c) and SubDrawColumns (floor.c). They are
// not accepted in src, so both functions stay drafts.
//
// Why these bytes do not come out of C, as far as it is known:
// - cc1 2.7.2 turns the load of a signed halfword at an offset into lh only when it does not know the bits of the
//   base. Otherwise it is lhu with two shifts. It knows them for a pointer whose only value is 0x1F800000, also
//   through copies and parameters of inline functions.
// - The original has both kinds from one register. In SubDrawSeaFloor all is addressed by s0: the last test of x1
//   before the loops is lhu with a shift, the tests of the row and the column in the loops are lh. SubDrawColumns loads
//   the places in v with lh and all other signed halfwords with lhu and two shifts, everything from t3.
// - The lhu of the four heights in SubDrawSeaFloor are nearer to C: with plain loads the size is right, and
//   24 lines differ (12 without the registers). With plain loads for the lh: 12 lines, 24 bytes too many; for both: 33.
//
// This is evidence for assembly macros of the author, not proof:
// - for it: the loads stand in pairs before what uses them, and nothing is scheduled across them;
// - against it: the values go to plain C and not to the GTE, and no macro in include/psxsdk loads with lh (gte_ldsv and
//   gte_ldlv0 use lhu).
//
// A pointer with a second value that cc1 does not know (tried: "work++; work--;" behind the loops) gives every lh of
// the loops, but then the test of x1 before them is lh as well. Forms of the loads that give no lh at 4 and 6 in
// the whole function of JP: inline functions for the range with u32, s16 or a pointer, bit fields, words, a 64 bit
// word, volatile, a pointer of the block, the pointer fixed to s0. SEA_WORK in place of the pointer gives lh, but each
// with its own lui. In 29000 random programs the only lh at an offset was at 2, from the upper half of the word at 0.
// Base and offset are apart, because a memory operand makes the draft of floor.c worse.
#define gte_lh(value, base, offset) __asm__ volatile("lh %0,%2(%1)" : "=r"(value) : "r"(base), "i"(offset))
#define gte_lhu(value, base, offset) __asm__ volatile("lhu %0,%2(%1)" : "=r"(value) : "r"(base), "i"(offset))

#endif
