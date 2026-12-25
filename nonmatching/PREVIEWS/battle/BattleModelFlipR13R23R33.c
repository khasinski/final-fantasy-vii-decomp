#include "common.h"

// Negates column 3 of the GTE rotation matrix (R13, R23, R33); the halves are
// packed two to a control register.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define BattleModelFlipR13R23R33_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define BattleModelFlipR13R23R33_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
void BattleModelFlipR13R23R33_c(void) __asm__("BattleModelFlipR13R23R33");
void BattleModelFlipR13R23R33_c(void) {
    u32 v;

    BattleModelFlipR13R23R33_cfc2(v, 1);
    if (v & 0xFFFF) {
        v ^= 0xFFFF;
        v += 1;
        BattleModelFlipR13R23R33_ctc2(v, 1);
    }
    BattleModelFlipR13R23R33_cfc2(v, 2);
    v ^= 0xFFFF0000;
    v += 0x10000;
    BattleModelFlipR13R23R33_ctc2(v, 2);
    BattleModelFlipR13R23R33_cfc2(v, 4);
    if (v & 0xFFFF) {
        v ^= 0xFFFF;
        v += 1;
        BattleModelFlipR13R23R33_ctc2(v, 4);
    }
}
