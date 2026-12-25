#include "common.h"

// Negates column 2 of the GTE rotation matrix (R12, R22, R32); the halves are
// packed two to a control register.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define BattleModelFlipR12R22R32_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define BattleModelFlipR12R22R32_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
void BattleModelFlipR12R22R32_c(void) __asm__("BattleModelFlipR12R22R32");
void BattleModelFlipR12R22R32_c(void) {
    u32 v;

    BattleModelFlipR12R22R32_cfc2(v, 0);
    v ^= 0xFFFF0000;
    v += 0x10000;
    BattleModelFlipR12R22R32_ctc2(v, 0);
    BattleModelFlipR12R22R32_cfc2(v, 2);
    if (v & 0xFFFF) {
        v ^= 0xFFFF;
        v += 1;
        BattleModelFlipR12R22R32_ctc2(v, 2);
    }
    BattleModelFlipR12R22R32_cfc2(v, 3);
    v ^= 0xFFFF0000;
    v += 0x10000;
    BattleModelFlipR12R22R32_ctc2(v, 3);
}
