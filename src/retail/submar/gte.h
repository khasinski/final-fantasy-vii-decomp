#ifndef RETAIL_SUBMAR_GTE_H
#define RETAIL_SUBMAR_GTE_H

#include <common.h>
#include <libgte.h>
#include <inline_c.h>

// Registers of the GTE by number: 0 to 5 are the vectors, 8 to 11 are IR0 to IR3, 25 to 27 are
// MAC1 to MAC3, 30 takes a number whose leading zeros are counted in 31. With ctc2 0 to 4 are the
// rotation, 8 to 10 the light matrix.
#define gte_mtc2(value, reg) __asm__ volatile("mtc2 %z0,$" #reg : : "rJ"(value))
#define gte_ctc2(value, reg) __asm__ volatile("ctc2 %z0,$" #reg : : "rJ"(value))
#define gte_mfc2(value, reg) __asm__ volatile("mfc2 %0,$" #reg : "=r"(value))
#define gte_mfc2_n(value, reg) __asm__ volatile("mfc2 %0,$" #reg "; nop" : "=r"(value))

#define gte_readsxy2(value) __asm__ volatile("mfc2 %0,$14; nop" : "=r"(value))

#define gte_readsxy1(value) __asm__ volatile("mfc2 %0,$13; nop" : "=r"(value))
#define gte_readsz12(z1, z2) __asm__ volatile("mfc2 %0,$17; mfc2 %1,$18; nop" : "=r"(z1), "=r"(z2))
// Screen places into a line that the GTE commands of the SDK have no macro for.
#define gte_stline0(line) __asm__ volatile("swc2 $12,8(%0)" : : "r"(line) : "memory")
#define gte_stline01(line) __asm__ volatile("swc2 $12,8(%0); swc2 $13,12(%0)" : : "r"(line) : "memory")
#define gte_rtps_nop() __asm__ volatile("nop; nop; .word 0x4A180001; nop")

// Without waiting for the result of the last command.
#define gte_rtpt_b() __asm__ volatile(".word 0x4A280030")
#define gte_readflag_b(value) __asm__ volatile("cfc2 %0,$31" : "=r"(value))
// With the waiting on both sides.
#define gte_readflag_n(value) __asm__ volatile("nop; cfc2 %0,$31; nop" : "=r"(value))
#define gte_stsxy3_b(xy0, xy1, xy2)                                                                \
    __asm__ volatile("swc2 $12,%0; swc2 $13,%1; swc2 $14,%2" : "=m"(xy0), "=m"(xy1), "=m"(xy2))
#define gte_nclip_b() __asm__ volatile(".word 0x4B400006")
#define gte_avsz3_b() __asm__ volatile(".word 0x4B58002D")
#define gte_dpcl_b() __asm__ volatile(".word 0x4A680029")
// One word of a structure for the three colours.
#define gte_ldlight(base, offset)                                                                  \
    __asm__ volatile("lwc2 $9,%1(%0); lwc2 $10,%1(%0); lwc2 $11,%1(%0)" : : "r"(base), "i"(offset))
#define gte_stsxy3_f3(prim)                                                                        \
    __asm__ volatile("swc2 $12,8(%0); swc2 $13,12(%0); swc2 $14,16(%0)" : : "r"(prim) : "memory")
#define gte_readsz_b(z1, z2, z3)                                                                   \
    __asm__ volatile("mfc2 %0,$17; mfc2 %1,$18; mfc2 %2,$19" : "=r"(z1), "=r"(z2), "=r"(z3))

#define gte_readsxy_b(xy0, xy1, xy2)                                                               \
    gte_mfc2(xy0, 12);                                                                             \
    gte_mfc2(xy1, 13);                                                                             \
    gte_mfc2(xy2, 14)
#define gte_readrgb(value) __asm__ volatile("mfc2 %0,$22; nop" : "=r"(value))
#define gte_readside(value) __asm__ volatile("mfc2 %0,$24; nop" : "=r"(value))

#define gte_ldir(x, y, z)                                                                          \
    gte_mtc2(x, 9);                                                                                \
    gte_mtc2(y, 10);                                                                               \
    gte_mtc2(z, 11)
#define gte_readzeros(value) __asm__ volatile("mfc2 %0,$31; nop" : "=r"(value))
#define gte_waitzeros(value) __asm__ volatile("nop; nop; mfc2 %0,$31; nop" : "=r"(value))
#define gte_readir(x, y, z)                                                                        \
    __asm__ volatile("mfc2 %0,$9; mfc2 %1,$10; mfc2 %2,$11" : "=r"(x), "=r"(y), "=r"(z))
#define gte_readmac(x, y, z)                                                                       \
    __asm__ volatile("mfc2 %0,$25; mfc2 %1,$26; mfc2 %2,$27" : "=r"(x), "=r"(y), "=r"(z))

// The products of vector 0 and of vector 1 with the light matrix.
#define gte_llv0() __asm__ volatile("nop; nop; .word 0x4A4A6012")
#define gte_llv1_b() __asm__ volatile(".word 0x4A4AE012")

#define gte_sqr0() __asm__ volatile("nop; nop; .word 0x4AA00428")
// The outer product of the diagonal of the rotation and IR.
#define gte_op0() __asm__ volatile("nop; nop; .word 0x4B78000C")
#define gte_ldlvl(v) __asm__ volatile("lwc2 $9,0(%0); lwc2 $10,4(%0); lwc2 $11,8(%0)" : : "r"(v))
// The same in three steps, which keeps the address in one register.
#define gte_ldlvl3(v)                                                                              \
    __asm__ volatile("lwc2 $9,0(%0)" : : "r"(v));                                                  \
    __asm__ volatile("lwc2 $10,4(%0)" : : "r"(v));                                                 \
    __asm__ volatile("lwc2 $11,8(%0)" : : "r"(v))
// Like gte_stlvnl, but the compiler addresses the three words.
#define gte_stmac(v)                                                                               \
    __asm__ volatile("swc2 $25,%0; swc2 $26,%1; swc2 $27,%2"                                       \
                     : "=m"((v)->vx), "=m"((v)->vy), "=m"((v)->vz))
#define gte_ldsv(v)                                                                                \
    __asm__ volatile("lhu $12,0(%0); lhu $13,2(%0); lhu $14,4(%0);"                                \
                     "mtc2 $12,$9; mtc2 $13,$10; mtc2 $14,$11"                                     \
                     : : "r"(v) : "$12", "$13", "$14")
#define gte_ldflat(v) __asm__ volatile("lwc2 $9,0(%0); mtc2 $0,$10; lwc2 $11,8(%0)" : : "r"(v))

#define gte_ldv1(v) __asm__ volatile("lwc2 $2,0(%0); lwc2 $3,4(%0)" : : "r"(v))
#define gte_ldv2(v) __asm__ volatile("lwc2 $4,0(%0); lwc2 $5,4(%0)" : : "r"(v))
#define gte_llv1_n() __asm__ volatile("nop; .word 0x4A4AE012")
#define gte_llv2_n() __asm__ volatile("nop; .word 0x4A4B6012")

#define gte_gpf0_b() __asm__ volatile(".word 0x4B90003D")
#define gte_gpf12() __asm__ volatile("nop; nop; .word 0x4B98003D")

// Takes a matrix for the place, the light and its colours, without colours of the background and the distance.
// Every instruction has its line, because the assembler looks for the use of a loaded register by lines.
#define gte_SetPlaceAndLight(mat)                                                                  \
    __asm__ volatile("lw $12,20(%0)\n lw $13,24(%0)\n ctc2 $12,$5\n"                               \
                     "lw $14,28(%0)\n ctc2 $13,$6\n ctc2 $14,$7\n"                                \
                     "lw $12,0(%0)\n lw $13,4(%0)\n ctc2 $12,$8\n ctc2 $13,$9\n"                  \
                     "lw $12,8(%0)\n lw $13,12(%0)\n lw $14,16(%0)\n"                             \
                     "ctc2 $12,$10\n ctc2 $13,$11\n ctc2 $14,$12\n"                               \
                     "addu $8,$0,$0\n addu $9,$0,$0\n addu $10,$0,$0\n"                           \
                     "ctc2 $8,$13\n ctc2 $9,$14\n ctc2 $10,$15\n"                                 \
                     "lw $12,0(%0)\n lw $13,4(%0)\n ctc2 $12,$16\n ctc2 $13,$17\n"                \
                     "lw $12,8(%0)\n lw $13,12(%0)\n lw $14,16(%0)\n"                             \
                     "ctc2 $12,$18\n ctc2 $13,$19\n ctc2 $14,$20\n"                               \
                     "ctc2 $10,$21\n ctc2 $8,$22\n ctc2 $9,$23"                                   \
                     : : "r"(mat) : "$8", "$9", "$10", "$12", "$13", "$14")

// The rotation by the vector of a register pair. The "b" ones do not wait for the registers.
#define GTE_RTV0_B ".word 0x4A486012;"
#define GTE_RTV1_B ".word 0x4A48E012;"
#define GTE_RTV2_B ".word 0x4A496012;"
#define GTE_RTV0 "nop; nop;" GTE_RTV0_B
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
                     "\n sh $12,%0\n sh $13,%1\n sh $14,%2"                                       \
                     : "=m"((mat).m[0][column]), "=m"((mat).m[1][column]), "=m"((mat).m[2][column]) \
                     : : "$12", "$13", "$14")

// Takes the place that the last product has given as the shift.
#define gte_macplace()                                                                             \
    __asm__ volatile("mfc2 $12,$25; mfc2 $13,$26; mfc2 $14,$27;"                                   \
                     "ctc2 $12,$5; ctc2 $13,$6; ctc2 $14,$7"                                       \
                     : : : "$12", "$13", "$14")

#define gte_nop() __asm__ volatile("nop")

// The second and the third place on the screen into a triangle; the first is where that of a line is.
#define gte_stpoly12(poly) __asm__ volatile("swc2 $13,16(%0); swc2 $14,24(%0)" : : "r"(poly) : "memory")

// MAC1 alone, as the result of a scalar product.
#define gte_readmac1(value) __asm__ volatile("nop; mfc2 %0,$25; nop" : "=r"(value))

// MAC1 and MAC3, as the squares of X and Z.
#define gte_readmac13(x, z) __asm__ volatile("mfc2 %0,$25; mfc2 %1,$27; nop" : "=r"(x), "=r"(z))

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
