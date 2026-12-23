//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicEmber;
extern SpriteAnim g_MagicEmberFrames;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

void MagicDrawEmber(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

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
