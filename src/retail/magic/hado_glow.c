//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

#define GLOW_FRAMES 40
#ifndef GLOW_DEPTH
#define GLOW_DEPTH 0
#endif

extern EffectPosSlot g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicGlow;

// A flickering ball of light that swells and shrinks over half a sine.
void MagicDrawGlow(void) {
    EffectPosSlot* effect = CURRENT_EFFECT;
    s16 level = rsin(effect->frame * 51) >> 5;
    s16 scale = level * 128 + 4096;

    BattleSetBillboardMatrix(&effect->pos, scale, GLOW_DEPTH);
    g_MagicGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == GLOW_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
