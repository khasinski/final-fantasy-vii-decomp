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
extern SpriteRenderDesc g_MagicStar;

// Seen for two frames, the second time at half the size.
void MagicDrawStar(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    s16 size;

    if (effect->frame != 0) {
        size = effect->size >> 1;
    } else {
        size = effect->size;
    }
    BattleSetBillboardMatrix(&effect->pos, size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->kind == 2 || effect->kind == 5) {
            if (effect->frame != 0) {
                BattleFixedPointRampReconfigure(1);
            } else {
                BattleFixedPointRampInit(1);
            }
        }
        effect->frame++;
    }
}
