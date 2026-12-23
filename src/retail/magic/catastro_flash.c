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
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;

void MagicDrawFlash(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x5000, 0);
    g_MagicFlash.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
