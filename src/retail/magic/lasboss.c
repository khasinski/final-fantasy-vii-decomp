//! PSYQ=3.3 CC1=2.6.3
#include "lasboss.h"

extern SpriteRenderDesc g_MagicSpark;
extern void* g_BattlePrim;

// Red light that dies away, white at first.
void MagicDrawFlash(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;
    s16 level = (60 - effect->frame * 3) * 4;

    if (level < 0) {
        level = 0;
    }
    g_BattlePrim = BattleAddScreenFlash((s16)((60 - effect->frame) * 4), level, level);
    if (!g_BattlePaused) {
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSpark(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
