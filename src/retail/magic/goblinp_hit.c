//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 spread;
    s16 lift;
    s16 height;
    s16 speed;
    s16 acceleration;
    s16 kind;
    s16 pad1A[3];
} MagicPunchEffect;

extern MagicPunchEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicHit;

void MagicDrawHit(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;

    g_MagicHit.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
