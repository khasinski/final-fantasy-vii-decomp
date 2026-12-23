//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A[3];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicImpact;
extern s32 g_MagicImpactFrameCount; // of its animation

void MagicDrawImpact(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicImpact.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicImpact, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicImpactFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
