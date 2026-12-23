//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicAtomicEffect;

extern MagicAtomicEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicLight;
extern SpriteAnim* g_MagicLightFrames[2];

// Flickers in size.
void MagicDrawLight(void) {
    MagicAtomicEffect* effect = CURRENT_EFFECT;
    s32 flicker = effect->frame % 2 * 1024;

    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->kind == 0 ? 0x1000 + flicker : 0x2000 + flicker), -800);
    g_MagicLight.frames = g_MagicLightFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicLight, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 48) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
