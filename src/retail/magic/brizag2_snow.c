//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

extern MagicIceEffect g_BattleEffectSlots[];

extern SpriteRenderDesc g_MagicSnow;

// Twenty puffs of dust, blown apart. Nothing starts this.
void MagicDrawSnow(void) {
    MagicIceEffect* effect = CURRENT_EFFECT;
    s32 i;
    s32 j;

    g_MagicSnow.frameIndex = effect->frame >> 1;
    i = effect->step;
    for (j = 0; j < 20; j++) {
        BattleSetBillboardMatrix(&g_MagicFlakes[i].pos, g_MagicFlakes[i].pos.pad, -(g_MagicFlakes[i].pos.pad >> 4));
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSnow, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            g_MagicFlakes[i].pos.vx += g_MagicFlakes[i].velocity[0];
            g_MagicFlakes[i].pos.vy += g_MagicFlakes[i].velocity[1];
            g_MagicFlakes[i].pos.vz += g_MagicFlakes[i].velocity[2];
            g_MagicFlakes[i].velocity[0] += g_MagicFlakes[i].velocity[0] >> 3;
            g_MagicFlakes[i].velocity[1] -= g_MagicFlakes[i].velocity[1] >> 4;
            g_MagicFlakes[i].velocity[2] += g_MagicFlakes[i].velocity[2] >> 3;
        }
        if (++i >= FLAKE_COUNT) {
            i = 0;
        }
    }
    if (effect->frame >= 13) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
