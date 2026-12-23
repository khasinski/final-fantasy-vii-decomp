//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

extern MagicSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSplash;

// Thrown up; slows down and falls.
void MagicDrawSplash(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSplash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSplashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = ((effect->velocity.vx * 5) >> 3);
        effect->velocity.vy = ((effect->velocity.vy * 5) >> 3) - 10;
        effect->velocity.vz = ((effect->velocity.vz * 5) >> 3);
    }
}
