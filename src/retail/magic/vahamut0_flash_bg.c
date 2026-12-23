//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicDrawBgFlash(void) {
    Vahamut0Effect* slot = CURRENT_EFFECT;

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicBgTiles[g_MagicBgFlip]);
    g_MagicBgFlip ^= 1;
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 70) {
            slot->state = EFFECT_DONE;
        }
    }
}
