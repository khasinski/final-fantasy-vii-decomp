//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

extern KnightSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicEmber;
extern SpriteAnim g_MagicEmberFrames;

// A spark of an impact: it slows down on its way.
void MagicDrawEmber(void) {
    KnightSpriteEffect* effect = CURRENT_EFFECT;

    MagicSetSpriteMatrix(&effect->pos, 0x6000, 0);
    g_MagicEmber.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicEmber, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicEmberFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = (effect->velocity.vx * 15) >> 4;
        effect->velocity.vy = (effect->velocity.vy * 15) >> 4;
        effect->velocity.vz = (effect->velocity.vz * 15) >> 4;
    }
}
