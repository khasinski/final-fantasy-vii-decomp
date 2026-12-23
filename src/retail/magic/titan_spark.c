//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 pad16[5];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim g_MagicSparkFrames;

void MagicDrawSpark(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -128);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSparkFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
