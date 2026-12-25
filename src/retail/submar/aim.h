#ifndef RETAIL_SUBMAR_AIM_H
#define RETAIL_SUBMAR_AIM_H

#include "submar.h"
#include "gte.h"

typedef struct {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ VECTOR side;
} AimWork;

#define AIM_WORK ((AimWork*)0x1F800000)

// The root of the squares that the GTE has for X and Z.
// The registers are fixed because the original has t4 to t6 here, while the compiler gives a variable the lowest
// register that is free during its life and nothing in either caller holds a2 to t3. Temporary, see
// docs/submar-exceptions.md.
static inline s32 SubLengthXZ(void) {
    register s32 square __asm__("$12");
    register s32 shift __asm__("$13"); // first the square of Z
    register s32 zeros __asm__("$14");

    gte_readmac13(square, shift);
    square += shift;
    gte_ldlzc(square);
    gte_waitzeros(zeros);
    zeros = (zeros >> 1) << 1;
    shift = (31 - zeros) / 2;
    SUB_ROOT_PLACE(square, zeros);
    return (g_SubSqrt[square - 64] << shift) >> 12;
}

#endif
