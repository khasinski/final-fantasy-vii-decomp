#include "common.h"

// GTE control register access. The coprocessor delay slot is part of the read.
#define gte_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define gte_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))

// Negates the first column of the GTE rotation matrix (R11, R21, R31).
void BattleModelFlipR11R21R31(void) {
    register u32 packed asm("$2");

    gte_cfc2(packed, 0);
    if (packed & 0xFFFF) {
        packed ^= 0xFFFF;
        packed += 1;
        gte_ctc2(packed, 0);
    }
    gte_cfc2(packed, 1);
    packed ^= 0xFFFF0000;
    packed += 0x10000;
    gte_ctc2(packed, 1);
    gte_cfc2(packed, 3);
    if (packed & 0xFFFF) {
        packed ^= 0xFFFF;
        packed += 1;
        gte_ctc2(packed, 3);
    }
}
