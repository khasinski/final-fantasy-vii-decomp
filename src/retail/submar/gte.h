#ifndef RETAIL_SUBMAR_GTE_H
#define RETAIL_SUBMAR_GTE_H

#include <common.h>
#include <libgte.h>
#include <inline_c.h>

// What the module needs beside the macros of the SDK, which are in inline_c.h. Each group says why those do not fit.

// Registers of the GTE by number, from and to registers of the compiler. The SDK moves most of them only through
// memory. 0 to 5 are the vectors, 9 to 11 are IR1 to IR3, 12 to 14 the places on the screen, 17 to 19 the depths,
// 25 to 27 are MAC1 to MAC3, and 31 is the number of leading zeros of what gte_ldlzc has set. With ctc2 0 to 4 are the
// rotation and 8 to 10 the light matrix.
#define gte_mtc2(value, reg) __asm__ volatile("mtc2 %z0,$" #reg : : "rJ"(value))
#define gte_ctc2(value, reg) __asm__ volatile("ctc2 %z0,$" #reg : : "rJ"(value))
#define gte_mfc2(value, reg) __asm__ volatile("mfc2 %0,$" #reg : "=r"(value))
// The nop is for a value that the next instruction uses.
#define gte_mfc2_n(value, reg) __asm__ volatile("mfc2 %0,$" #reg "; nop" : "=r"(value))

// The same registers by name.
#define gte_ldir(x, y, z)                                                                          \
    gte_mtc2(x, 9);                                                                                \
    gte_mtc2(y, 10);                                                                               \
    gte_mtc2(z, 11)
#define gte_readmac(x, y, z)                                                                       \
    gte_mfc2(x, 25);                                                                               \
    gte_mfc2(y, 26);                                                                               \
    gte_mfc2(z, 27)
#define gte_readmac1(value)                                                                        \
    gte_nop();                                                                                     \
    gte_mfc2_n(value, 25)
#define gte_readmac13(x, z)                                                                        \
    gte_mfc2(x, 25);                                                                               \
    gte_mfc2_n(z, 27)
#define gte_readsxy1(value) gte_mfc2_n(value, 13)
#define gte_readsxy2(value) gte_mfc2_n(value, 14)
#define gte_readsxy_b(xy0, xy1, xy2)                                                               \
    gte_mfc2(xy0, 12);                                                                             \
    gte_mfc2(xy1, 13);                                                                             \
    gte_mfc2(xy2, 14)
#define gte_readsz12(z1, z2)                                                                       \
    gte_mfc2(z1, 17);                                                                              \
    gte_mfc2_n(z2, 18)
#define gte_readsz_b(z1, z2, z3)                                                                   \
    gte_mfc2(z1, 17);                                                                              \
    gte_mfc2(z2, 18);                                                                              \
    gte_mfc2(z3, 19)
#define gte_readrgb(value) gte_mfc2_n(value, 22)
#define gte_readside(value) gte_mfc2_n(value, 24)
#define gte_readzeros(value) gte_mfc2_n(value, 31)
#define gte_waitzeros(value)                                                                       \
    gte_nop();                                                                                     \
    gte_nop();                                                                                     \
    gte_mfc2_n(value, 31)

// One statement, because with three single ones SubSeaCutTwo gets X and Z in each other's registers.
#define gte_readir(x, y, z)                                                                        \
    __asm__ volatile("mfc2 %0,$9; mfc2 %1,$10; mfc2 %2,$11" : "=r"(x), "=r"(y), "=r"(z))

// gte_readflg without its nop.
#define gte_readflag_b(value) __asm__ volatile("cfc2 %0,$31" : "=r"(value))

// Places on the screen into a primitive. The macros of the SDK store all three, or take the address of each place,
// which costs an addition that the original does not have.
#define gte_stline0(line) __asm__ volatile("swc2 $12,8(%0)" : : "r"(line) : "memory")
#define gte_stline01(line) __asm__ volatile("swc2 $12,8(%0); swc2 $13,12(%0)" : : "r"(line) : "memory")
// The second and the third place into a triangle; the first is where that of a line is.
#define gte_stpoly12(poly) __asm__ volatile("swc2 $13,16(%0); swc2 $14,24(%0)" : : "r"(poly) : "memory")

// gte_stsxy3 and gte_stlvnl with places that the compiler addresses. The SDK takes addresses in registers, but the
// original stores with offsets from the start of the structure.
#define gte_stsxy3_b(xy0, xy1, xy2)                                                                \
    __asm__ volatile("swc2 $12,%0; swc2 $13,%1; swc2 $14,%2" : "=m"(xy0), "=m"(xy1), "=m"(xy2))
#define gte_stmac(v)                                                                               \
    __asm__ volatile("swc2 $25,%0; swc2 $26,%1; swc2 $27,%2"                                       \
                     : "=m"((v)->vx), "=m"((v)->vy), "=m"((v)->vz))

// Loads of IR1 to IR3 that differ from gte_ldlvl: in three steps, which puts the address in another register, with 0
// for Y, and with one word of a structure for all three.
#define gte_ldlvl3(v)                                                                              \
    __asm__ volatile("lwc2 $9,0(%0)" : : "r"(v));                                                  \
    __asm__ volatile("lwc2 $10,4(%0)" : : "r"(v));                                                 \
    __asm__ volatile("lwc2 $11,8(%0)" : : "r"(v))
#define gte_ldflat(v) __asm__ volatile("lwc2 $9,0(%0); mtc2 $0,$10; lwc2 $11,8(%0)" : : "r"(v))
// Temporary exception (see scratch/fleet/wyjatki.md): "$12" clobber keeps $12 free in SubDrawMines's loop
// (used only by SubDrawMines; inference from cc1 2.7.2 dumps, not certainty — see nonmatching/retail/submar/mines_draw.c).
#define gte_ldlight(base, offset)                                                                  \
    __asm__ volatile("lwc2 $9,%1(%0); lwc2 $10,%1(%0); lwc2 $11,%1(%0)"                            \
                     : : "r"(base), "i"(offset) : "$12")

// Products of matrices. gte_MulMatrix0 of the SDK waits for each column before it starts the next one; here the next
// product runs while the last one is stored, so the command stands in the middle of the statement. The "B" ones do not
// wait for the registers.
#define GTE_RTV1_B ".word 0x4A48E012;"
#define GTE_RTV2_B ".word 0x4A496012;"
#define GTE_RTV1 "nop; nop;" GTE_RTV1_B
#define GTE_RTV2 "nop; nop;" GTE_RTV2_B

// Starts the next product and puts the last one in the vector xy, z.
#define gte_rtnext(op, xy, z)                                                                      \
    __asm__ volatile("mfc2 $12,$9; mfc2 $13,$10; mfc2 $14,$11;" op                                 \
                     "andi $12,$12,0xFFFF; sll $13,$13,16; or $12,$12,$13; andi $14,$14,0xFFFF;"   \
                     "mtc2 $12,$" #xy "; mtc2 $14,$" #z                                            \
                     : : : "$12", "$13", "$14")

// Starts the next product and stores the last one at three places of a matrix.
#define gte_rtstore(op, mat, x, y, z)                                                              \
    __asm__ volatile("mfc2 $12,$9; mfc2 $13,$10; mfc2 $14,$11;" op                                 \
                     "sh $12," #x "(%0); sh $13," #y "(%0); sh $14," #z "(%0)"                     \
                     : : "r"(mat) : "$12", "$13", "$14", "memory")

// Starts the next product and stores the last one as a column of a matrix that the compiler addresses.
#define gte_rtcolumn(op, mat, column)                                                              \
    __asm__ volatile("mfc2 $12,$9; mfc2 $13,$10; mfc2 $14,$11;" op                                 \
                     "\n sh $12,%0\n sh $13,%1\n sh $14,%2"                                        \
                     : "=m"((mat).m[0][column]), "=m"((mat).m[1][column]), "=m"((mat).m[2][column]) \
                     : : "$12", "$13", "$14")

// Takes the place that the last product has given as the shift, without the way through memory of the SDK.
#define gte_macplace()                                                                             \
    __asm__ volatile("mfc2 $12,$25; mfc2 $13,$26; mfc2 $14,$27;"                                   \
                     "ctc2 $12,$5; ctc2 $13,$6; ctc2 $14,$7"                                       \
                     : : : "$12", "$13", "$14")

// A quotient without the checks for 0 and overflow that the compiler puts around a division.
#define SUB_DIV(quotient, a, b) __asm__ volatile("div $0,%1,%2; nop; mflo %0" : "=r"(quotient) : "r"(a), "r"(b))

// Shifts a square to the range of the tables of roots by the even number of its leading zeros.
#define SUB_ROOT_PLACE(square, zeros)                                                              \
    if ((zeros) == 32) {                                                                           \
        (square) = 0;                                                                              \
    }                                                                                              \
    if ((zeros) < 24) {                                                                            \
        (square) >>= 24 - (zeros);                                                                 \
    } else {                                                                                       \
        (square) <<= (zeros) - 24;                                                                 \
    }

#endif
