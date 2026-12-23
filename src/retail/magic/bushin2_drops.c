//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

extern Bushin2Effect g_BattleEffectSlots[];

// Draws the drops until the flash is over.
void MagicUpdateDrops(void) {
    Bushin2Effect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicDrop* drop = g_MagicDrops;

    for (g_MagicDropIndex = 0; g_MagicDropIndex < DROP_COUNT; g_MagicDropIndex++, drop++) {
        if (drop->startFrame == 1) {
            MagicDrawDrop();
            if (drop->startFrame == EFFECT_DONE) {
                drop->frame = 0;
                drop->startFrame = 0;
            }
        }
    }
    if (g_MagicDone == 1) {
        effect->startFrame = EFFECT_DONE;
    }
}
