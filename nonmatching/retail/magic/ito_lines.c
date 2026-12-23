//! PSYQ=3.3 CC1=2.6.3
// ito 0x440: one register copy is missing.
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
