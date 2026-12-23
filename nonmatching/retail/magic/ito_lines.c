//! PSYQ=3.3 CC1=2.6.3
// ito 0x440: one register copy is missing. The original loads the frame, copies it, compares the first register with 32
// and subtracts the copy from 40. With s16 or s32 copies cse merges the two; a u16 copy stays but adds an andi.
// A u16 copy also takes 8 bytes of stack by itself, so the unused SVECTOR below is probably that copy and not a local.
#include "ito.h"

extern MagicThreadLine g_MagicLines[LINE_COUNT];

void MagicUpdateLines(void) {
    MagicThreadEffect* effect = CURRENT_EFFECT;
    SVECTOR unused;
    s16 level;
    s16 i;

    if (effect->frame >= 32) {
        level = (THREAD_FRAMES - effect->frame) * 16;
    } else {
        level = 0x80;
    }
    MagicDrawLines(level);
    if (!g_BattlePaused) {
        for (i = 0; i < LINE_COUNT; i++) {
            if (g_MagicLines[i].used != 0) {
                if (++g_MagicLines[i].frame == LINE_FRAMES) {
                    g_MagicLines[i].used = 0;
                }
            }
        }
        if (++effect->frame == THREAD_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
