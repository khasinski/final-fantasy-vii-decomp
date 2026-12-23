//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

extern MagicSnowEffect g_BattleEffectSlots[];

extern SpriteRenderDesc g_MagicFlake;

// Eight of them, rising more and more slowly.
void MagicDrawRisingFlakes(void) {
    MagicSnowEffect* effect = CURRENT_EFFECT;
    s32 i;
    s32 j;
    s32 rise;

    g_MagicFlake.frameIndex = effect->frame;
    i = effect->first;
    for (j = 0; j < 8; j++) {
        rise = g_MagicFlakes[i].pos.pad;
        BattleSetBillboardMatrix(&g_MagicFlakes[i].pos, rise, -(rise >> 3));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlake, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            rise = g_MagicFlakes[i].rise;
            g_MagicFlakes[i].pos.vy += rise;
            g_MagicFlakes[i].rise = rise - (rise >> 4);
        }
        if (++i >= FLAKE_COUNT) {
            i = 0;
        }
    }
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
