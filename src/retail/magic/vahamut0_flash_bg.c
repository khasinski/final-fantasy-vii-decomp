//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0BgFlashEffect;

extern Vahamut0BgFlashEffect g_BattleEffectSlots[];

void MagicDrawBgFlash(void) {
    Vahamut0BgFlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicBgTiles[g_MagicBgFlip]);
    g_MagicBgFlip ^= 1;
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 70) {
            slot->state = -1;
        }
    }
}
