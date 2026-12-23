//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"

#ifndef PUFF_DEPTH
#define PUFF_DEPTH 0
#endif

extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffAnims[];

void MagicDrawPuff(void) {
    MagicJammerEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, PUFF_DEPTH);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffAnims[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == g_MagicPuffAnims[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
