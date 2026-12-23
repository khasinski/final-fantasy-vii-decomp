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
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicPuffFrameCount; // of its animation

void MagicDrawPuff(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MATRIX* view = BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);

    g_MagicPuff.frameIndex = effect->frame;
    if (view->t[2] > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[view->t[2] >> 4], 0x20);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == g_MagicPuffFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
