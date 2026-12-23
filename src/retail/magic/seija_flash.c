//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 kind;
    s16 pad1C;
    s16 caster;
} MagicSwordEffect;

extern MagicSwordEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim* g_MagicFlashFrames[];
extern void* g_BattlePrim;

void MagicDrawFlash(void) {
    MagicSwordEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    g_MagicFlash.frames = g_MagicFlashFrames[effect->kind];
    g_MagicFlash.color.r = g_MagicFlash.color.g = g_MagicFlash.color.b = 128 - effect->frame * 12;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vy -= 400;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
