//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 kind;
    s16 target;
    s16 caster;
} MagicPowderEffect;

extern MagicPowderEffect g_BattleEffectSlots[];
extern s16 g_MagicFlashDone;
extern s16 g_MagicFlashLevel;
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffFrames[];
extern void* g_BattlePrim;

void MagicDrawFlash(void) {
    MagicPowderEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, 0, g_MagicFlashLevel);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            g_MagicFlashLevel += 3;
        }
        if (effect->frame >= 85) {
            g_MagicFlashLevel -= 3;
        }
        if (++effect->frame == 100) {
            g_MagicFlashDone = 1;
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The first kind is larger and sinks.
void MagicDrawPuff(void) {
    MagicPowderEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->kind == 0 ? 0x3000 : 0x2000, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == 0) {
            effect->pos.vy += 20;
        }
        if (++effect->frame == g_MagicPuffFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

