//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

extern MagicSnowEffect g_BattleEffectSlots[];

extern SpriteRenderDesc g_MagicFlake;

// Eight of them, rising more and more slowly. Nothing starts this.
void MagicDrawRisingFlakes(void) {
    MagicSnowEffect* effect = CURRENT_EFFECT;
    s32 i;
    s32 j;
    s32 value;

    g_MagicFlake.frameIndex = effect->frame;
    i = effect->first;
    for (j = 0; j < 8; j++) {
        value = g_MagicFlakes[i].pos.pad; // the size
        BattleSetBillboardMatrix(&g_MagicFlakes[i].pos, value, -(value >> 3));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlake, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            value = g_MagicFlakes[i].rise;
            g_MagicFlakes[i].pos.vy += value;
            g_MagicFlakes[i].rise = value - (value >> 4);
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
