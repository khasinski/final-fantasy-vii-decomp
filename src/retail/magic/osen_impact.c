//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicImpact;
extern s32 g_MagicImpactFrameCount; // of its animation

void MagicDrawImpact(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MATRIX* view = BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);

    if (view->t[2] > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[view->t[2] >> 4], 0x20);
        g_MagicImpact.frameIndex = effect->frame;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicImpact, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicImpactFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
