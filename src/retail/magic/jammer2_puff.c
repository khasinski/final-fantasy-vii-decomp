//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 type;
    s16 pad16[5];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffAnims[3];

void MagicDrawPuff(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, -500);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == g_MagicPuffAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
