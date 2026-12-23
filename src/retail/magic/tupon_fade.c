//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

extern TuponFadeEffect g_BattleEffectSlots[];

void MagicDrawWhiteFade(void) {
    TuponFadeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 level;
    u8 c;

    if (!g_BattlePaused) {
        if (slot->step != 0) {
            level = slot->level + slot->step;
            slot->level = level;
            if (level <= 0) {
                slot->state = -1;
                g_MagicFadeSlot = NULL;
                return;
            }
            if (level > 0xFFFF) {
                slot->level = 0xFFFF;
                slot->step = 0;
            }
        }
    }
    c = ((u8*)&slot->level)[1];
    g_MagicFadeTiles[g_MagicFadeFlip].r0 = g_MagicFadeTiles[g_MagicFadeFlip].g0 = g_MagicFadeTiles[g_MagicFadeFlip].b0 =
        c;
    AddPrim(&g_cDb->otFront[2], &g_MagicFadeTiles[g_MagicFadeFlip]);
    g_MagicFadeFlip ^= 1;
}

void MagicStartWhiteFade(s32 frames) {
    TuponFadeEffect* slot;
    s32 step;

    if (g_MagicFadeSlot == NULL) {
        slot = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWhiteFade)];
        step = 0x10000 / frames;
        g_MagicFadeSlot = slot;
        slot->level = 0;
        slot->step = step;
    }
}

void MagicFadeOutWhite(s32 frames) {
    if (g_MagicFadeSlot != NULL) {
        g_MagicFadeSlot->step = -g_MagicFadeSlot->level / frames;
    }
}
