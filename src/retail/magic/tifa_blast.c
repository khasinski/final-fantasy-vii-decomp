//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 pad0E[5];
    s16 palette;
    s16 duration;
    s16 pad1C[2];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBlast;

void MagicDrawBlast(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    g_MagicBlast.frameIndex = effect->frame | 0x8000;
    g_MagicBlast.clutBias = effect->palette << 6;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
