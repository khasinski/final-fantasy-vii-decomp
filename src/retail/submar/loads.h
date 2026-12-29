#ifndef RETAIL_SUBMAR_LOADS_H
#define RETAIL_SUBMAR_LOADS_H

// Temporary exception: halfword loads in inline assembly for SubDrawSeaFloor
// (sea_draw.c) and SubDrawColumns (floor.c), see docs/submar-exceptions.md. The closest forms without it are in
// nonmatching/retail/submar.
//
// Why these bytes do not come out of C, as far as it is known:
// - cc1 2.7.2 turns the load of a signed halfword at an offset into lh only when it does not know the bits of the
//   base. Otherwise it is lhu with two shifts. It knows them for a pointer whose only value is 0x1F800000, also
//   through copies and parameters of inline functions.
// - The original has both kinds from one register. In SubDrawSeaFloor that is s0: the last test of x1
//   before the loops is lhu with a shift, the tests of the row and the column in the loops are lh. SubDrawColumns loads
//   the places in v with lh and all other signed halfwords with lhu and two shifts, everything from t3.
// - The lhu of the four heights in SubDrawSeaFloor are nearer to C: with plain loads the size is right, and
//   24 lines differ (12 without the registers). With plain loads for the lh: 12 lines, 24 bytes too many; for both: 33.
//
// This is evidence for assembly macros of the author, not proof:
// - for it: in SubDrawSeaFloor the loads stand in pairs before what uses them, and nothing is scheduled across them;
// - against it: the values go to plain C and not to the GTE, and no macro in include/psxsdk loads with lh (gte_ldsv and
//   gte_ldlv0 use lhu).
//
// A pointer with a second value that cc1 does not know (tried: "work++; work--;" behind the loops) gives every lh of
// the loops, but then the test of x1 before them is lh as well. Forms of the loads that give no lh at 4 and 6 in
// the whole function of JP: inline functions for the range with u32, s16 or a pointer, bit fields, words, a 64 bit
// word, volatile, a pointer of the block, the pointer fixed to s0. SEA_WORK in place of the pointer gives lh, but each
// with its own lui. In 29000 random programs the only lh at an offset was at 2, from the upper half of the word at 0.
//
// Tried later on a loop of ten lines first (asm that reads the base, two halfwords at 4 and 6, two unsigned tests),
// then on the whole functions, always in USA. "Known" is a base that is only ever set to the constant.
// 1. Types and pointers. With a known base all of these give lhu with shifts at 4 and 6: s16 fields, a structure of
//    two s16, a union of s32 and s16[2], s16[4], s16[2][2], bit fields, u16 with a cast, volatile fields or a volatile
//    area, the base as an int, a static const pointer, the parameter of an inline function. A copy of the pair to a
//    local variable gives lh from the stack or a lw with shifts, a pointer to the first field lh at 0 and lhu at 2.
//    A base that is an argument, a result or a global pointer gives lh at both, but the original loads the constant.
// 2. Compiler. 2.6.3 gives the same loads as 2.7.2; FORCE_MEM, no FORCE_ADDR, -O3, -funroll-loops, and -fno- with
//    cse-follow-jumps, cse-skip-blocks, strength-reduce, rerun-cse-after-loop, schedule-insns or schedule-insns2 do
//    not help SubDrawSeaFloor either (at best the 33 lines). Only -O1 and -fno-expensive-optimizations give lh from a
//    known base, but then for every load: the test of x1 before the loops is lh too, and other code changes
//    (SubDrawSeaFloor 1856 bytes, 55 lines; SubDrawColumns 3632 bytes, 319 lines).
// 3. Macros of include/psxsdk that load halfwords (inline_c.h, inline_o.h): all with lhu, into $12 to $15, never into a
//    variable of C.
//    A fuller list of the SDK macros (inline_n.h of nugget, in reference/) also has some with lh: gte_ldopv1SV,
//    gte_ldopv2SV, gte_ld_intpol_sv0 and gte_ld_intpol_sv1. They load 0, 2 and 4 into $12 to $14 and move them to the
//    GTE. Here lh goes to v0, v1 and a0 to a3 or t0, never to $12 to $14, in all 8 versions, so they are not it either.
//
// 4. Where the shifts come from (RTL dumps of cc1 2.7.2, "-da"): a signed load is expanded to lhu with two shifts by
//    16, and only the combine pass joins them to lh. With a known base it depends on the bits: base 0x1F800000 gives lh
//    only at 0, base 0x1F800004 at 4 and 6 but not at 2, base 0x1F800002 at 2 and 6 but not at 4. Probably combine
//    writes base + offset as base | offset when the two have no bit in common, which is no address any more.
// 5. The other discs. In all modules of the 8 versions and the two demos, each function that reads signed halfwords at
//    an offset from a register that is only ever 0x1F800000 has lhu with shifts alone (MAGIC, SNOBO, SNOBO2, SUBMAR).
//    Only SubDrawSeaFloor and SubDrawColumns have lh. No other place shows what the macro looked like.
// 6. A base in a union with an initializer: cc1 adds a clobber that leaves no instruction, and then does not know the
//    base any more. That gives every lh in the loops of SubDrawSeaFloor from plain C. But the test of x1 is lh too, and
//    "lui s0" goes to the start of the function: sched.c (birthing_insn_p) puts it late, as the original has it, only
//    for a register that is set once. A register that is set once to the constant is known in the whole function, so
//    these lh are no plain loads in C from s0 with this compiler.
//    The best form has SEA_WORK before the loops and the union from the loop of the colours on, 17 lines. Two names for
//    one constant, one of them in a union, look less like an author's code than two macros, so the macros stay.
//
// What this says about the original:
// - SubDrawSeaFloor: with "work++; work--;" the loops have every lh, and with SET_COLORS in a do while (0) the
//   four heights are in place but for the second lhu of each pair, which goes into the delay of a load. But then
//   "lui s0" goes to the start of the function and the test of x1 is lh. So the original has a known base.
// - A copy of the pointer for the loops, which cc1 does not know, keeps lhu for x1 and gives lh in the loops. But the
//   first pointer lives over no call and gets a0, so a move is left that the original does not have.
// - SubDrawColumns reads v[0] just after it has written it. In a small test cc1 with a known base takes the values from
//   the registers and does not load at all, with volatile it loads with lhu, and with an unknown base it moves each lh
//   up to its store. The original has eight stores and then three lh. Something keeps them in this order, as asm does.
//
// Base and offset are apart, because a memory operand makes the draft of floor.c worse.
//
// value = (s16)work->field and value = (u16)work->field
#define gte_lh(value, work, field)                                                                 \
    __asm__ volatile("lh %0,%2(%1)" : "=r"(value) : "r"(work), "i"(OFFSET_OF(__typeof__(*(work)), field)))
#define gte_lhu(value, work, field)                                                                \
    __asm__ volatile("lhu %0,%2(%1)" : "=r"(value) : "r"(work), "i"(OFFSET_OF(__typeof__(*(work)), field)))

#endif
