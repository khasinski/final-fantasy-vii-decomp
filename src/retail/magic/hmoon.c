//! PSYQ=3.3 CC1=2.6.3
#include "hmoon.h"

extern SpriteRenderDesc g_MagicDust;

void MagicDrawDust(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    u8 grey;

    g_MagicDust.frameIndex = effect->frame;
    if (effect->frame >= 9) {
        grey = 0x60 - (effect->frame - 9) * 16;
    } else {
        grey = 0x60;
    }
    g_MagicDust.color.r = g_MagicDust.color.g = g_MagicDust.color.b = grey;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx >> 3;
        effect->velocity.vz -= effect->velocity.vz >> 3;
        effect->frame++;
    }
}
