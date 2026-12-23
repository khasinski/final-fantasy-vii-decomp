//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10;
    s16 accelY;
    s16 spriteScale;
    s16 pad16[3];
    s16 endFrame;
    s16 delay;
} TifaRiseSparkEffect;

extern TifaRiseSparkEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicRiseSpark;

void MagicDrawRiseSpark(void) {
    TifaRiseSparkEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < effect->delay) {
        if (!g_BattlePaused) {
            effect->frame = frame + 1;
        }
        return;
    }
    if (frame >= 2) {
        frame = -0x80 - ((frame - 2) << 4);
    } else {
        frame = 0x80;
    }
    g_MagicRiseSpark.color.r = g_MagicRiseSpark.color.g = g_MagicRiseSpark.color.b = frame;
    BattleSetBillboardMatrix(&effect->pos, effect->spriteScale, -(effect->spriteScale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRiseSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->endFrame) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velY;
        effect->velY += effect->accelY;
        if (effect->velY > 0) {
            effect->velY >>= 1;
        }
        effect->accelY += effect->accelY >> 5;
        effect->frame++;
    }
}
