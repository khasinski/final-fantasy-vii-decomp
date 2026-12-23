#ifndef RETAIL_SUBMAR_AIM_H
#define RETAIL_SUBMAR_AIM_H

#include "submar.h"
#include "gte.h"

typedef struct {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ VECTOR side;
} AimWork;

#define AIM_WORK ((AimWork*)0x1F800000)

static s32 SubAtan2(s32 y, s32 x);
static s32 SubNormalize(VECTOR* v);

// The root of the squares that the GTE has for X and Z. In all versions the original has its three values in t4 to t6
// from the first instruction to the last. It is no asm macro: the compiler made the division by 2 and filled the delay
// slots with these registers, which it does not choose while lower ones are free.
static inline s32 SubLengthXZ(void) {
    register s32 square __asm__("$12");
    register s32 shift __asm__("$13");
    register s32 zeros __asm__("$14");

    gte_readmac13(square, shift);
    square += shift;
    gte_mtc2(square, 30);
    gte_waitzeros(zeros);
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    SUB_ROOT_PLACE(square, zeros);
    return (g_SubSqrt[square - 64] << shift) >> 12;
}

#endif
