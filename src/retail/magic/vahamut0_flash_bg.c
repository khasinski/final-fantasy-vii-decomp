//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicDrawBgFlash(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicBgTiles[g_MagicBgFlip]);
    g_MagicBgFlip ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 70) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
