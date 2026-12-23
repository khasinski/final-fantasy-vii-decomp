//! PSYQ=3.3 CC1=2.6.3
// NONMATCHING: MagicAddMoonLines, hmoon 0x5E8, 716 bytes, open in all 8 versions at the same address. The size is right
// and 2 lines differ in each version, as one instruction stands in another place: the original adds tpageBase to the
// row before the store of u0, here it comes after it.
// The inline function changes its parameter: a variable with two values is no counter for the loop pass, so clut and
// tpage are not turned into counters of their own. (Earlier drafts did this with "row = i" at the head of the body and
// "row <<= 8" later; the notes on "row = i" mean that form, the code is the same.) With the four words stored in the
// order 0, 1, 2, 3 the order of the instructions is right, but clut and tpage change registers (12 lines).
// Why (dumps of cc1): local-alloc gives v0 to the group of variables with the higher uses/lifetime. row, tpage and
// tpage + 0x100 are one group (they die into each other), clut and clut + 0x100 the other. In the original clut has v0.
// With the stores 0, 2, 1, 3 clut wins, but tpage is added too late; with 0, 1, 2, 3 the additions are right, but the
// row group wins (64/8 against 30/5). It loses if u3 is stored after the length is set: then all these registers and
// additions are right, but u3 is stored too late. Something in the original weakens the row group or strengthens clut.
// Without "row = i" clut and tpage become counters: gcc weighs 28 * lifetime * 2 against 98 instructions, so only a
// value used once stays. Storing clutBase + (i << 8) and tpageBase + (i << 8) directly and reading them back for u2 and
// u3 gives all registers and the order without "row = i", but two loads too many.
// Same result as this draft (2): the base first and the row added in a second statement, a struct or an array of words
// for the primitive, an inline function that stores one word and the word + 0x100. Three: the stores of u0 and u2 each
// in a do while (0) of its own, order 0, 1, 2, 3. An inline function for all four words, the length through a variable,
// other do while (0) blocks, an inner loop over the two rows and row += 0x100 are worse.
// Worse: clut += 0x100, all other orders of the six stores, all loop forms, coordinates in another order.
// Second look, from the dumps of sched, lreg and sched2:
// - sched1 puts a variable that is set once directly before its first use, wherever its statement stands. So row, clut
//   and tpage can not be moved by the order of the statements, also not between the two "vy += 8".
// - A variable that is set twice (clut += 0x100, row += tpageBase, row used for another value too) is not treated like
//   that: its insns go up to the loads after RotAverage4 (25 differences). If row lives in another block too, it
//   gets a3.
//   The original therefore sets row, clut and tpage once each, at least after the first loop and cse passes.
// - The stores 0, 1, 2, length, 3 only get the right registers as the length then takes v0 while the row group lives;
//   sched2 can not move it behind u3 again.
// - No difference: the type of the stores (cast or struct member), four variables for the words.
//   CC1=2.7.2 is worse (17 lines).
// Third look, 57 forms, order 0, 1, 2, 3 unless noted:
// - The nearest relative is MagicDrawBand (nanntoka_band.c): "left + row", "right + row", "left + row + 0x10000" are
//   written out in the stores. With the row set once: 720 bytes, counters. With "row = i": 12 differences, only the
//   registers and what follows from them. "uv += 0x100" as in MagicDrawWave (dethfo.c) needs no "row = i", but the
//   additions go up to the loads (25 differences). A search of src/retail/magic for such words per line found no other.
// - Inline functions that change a parameter (base += row << 8, or row <<= 8) need no "row = i" either: again the 12
//   differences, with one word, two words, u and v apart, or all four words. Those that only return base + (row << 8)
//   give counters. (i + 1) << 8 for the lower edge is never folded: 732 bytes. A u8 row costs an andi, 720 bytes.
// - Copies of clut and tpage, chained assignments and results of inlines are gone before local-alloc: there clut always
//   has 10 weighted uses (3 of clut, 2 of clut + 0x100, twice each in the loop) and the row group 16.
// - By the formula log2(uses) * uses / lifetime clut wins with 4 more uses (two real ones, 42/5 against 64/8), or if
//   the row group loses one real use (42/8 against 30/5), or if tpage + 0x100 is no part of the row group.
// Still open: a form with the order 0, 1, 2, 3 in which the row group has fewer uses, or clut more.
#include "../../../src/retail/magic/hmoon.h"

// The texture word of a line: its row is the second byte.
static inline s32 MagicMoonTexture(s32 base, s32 row) {
    base += row << 8;
    return base;
}

// The picture goes on screen line by line, every line a little to the side of the last.
void MagicAddMoonLines(MagicMoonWork* work) {
    POLY_FT4* poly = g_MagicPrimBuffer;
    s32 angle = work->swayAngle;
    s32 grey = work->grey;
    s32 left;
    s32 right;
    s32 color;
    s32 sway;
    s32 clut;
    s32 tpage;
    s32 clutBase;
    s32 tpageBase;
    s32 i;

    work->vertices[0].vx = -0x400;
    work->vertices[0].vy = -0x400;
    work->vertices[0].vz = 0;
    work->vertices[1].vx = 0x400;
    work->vertices[1].vy = -0x400;
    work->vertices[1].vz = 0;
    work->vertices[2].vx = -0x400;
    work->vertices[2].vy = -0x3F8;
    work->vertices[2].vz = 0;
    work->vertices[3].vx = 0x400;
    work->vertices[3].vy = -0x3F8;
    work->vertices[3].vz = 0;
    color = (grey << 16) | (grey << 8) | grey;
    left = work->vertices[0].vx;
    right = work->vertices[1].vx;
    sway = 0;
    if (work->swayWidth != 0) {
        sway = (rsin(angle) * work->swayWidth) >> 12;
        angle += work->swayStep;
    }
    work->vertices[0].vx += sway;
    work->vertices[1].vx += sway;
    clutBase = 0x78080000;
    tpageBase = 0x2C00FF;
    for (i = 0; i < MOON_LINES; i++, poly++) {
        sway = 0;
        if (work->swayWidth != 0) {
            sway = (rsin(angle) * work->swayWidth) >> 12;
            angle += work->swayStep;
        }
        work->vertices[2].vx = left + sway;
        work->vertices[3].vx = right + sway;
        work->otz = RotAverage4(&work->vertices[0], &work->vertices[1], &work->vertices[2], &work->vertices[3],
                                (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &work->p,
                                &work->flag);
        work->vertices[0].vx = work->vertices[2].vx;
        work->vertices[1].vx = work->vertices[3].vx;
        work->vertices[0].vy = work->vertices[2].vy;
        work->vertices[1].vy = work->vertices[3].vy;
        work->vertices[2].vy += 8;
        work->vertices[3].vy += 8;
        clut = MagicMoonTexture(clutBase, i);
        tpage = MagicMoonTexture(tpageBase, i);
        *(s32*)&poly->u0 = clut;
        *(s32*)&poly->u2 = clut + 0x100;
        *(s32*)&poly->u1 = tpage;
        *(s32*)&poly->u3 = tpage + 0x100;
        *(s32*)&poly->r0 = color;
        setlen(poly, 9);
        if (work->semiTrans) {
            setcode(poly, 0x2E);
        } else {
            setcode(poly, 0x2C);
        }
        addPrim(&g_cDb->ot[work->otz >> 2], poly);
    }
    g_MagicPrimBuffer = poly;
}
