//! PSYQ=3.3 CC1=2.6.3
#include "toboe.h"

extern SpriteRenderDesc g_MagicStar;

// A star flies off the target and gets darker.
void MagicDrawStar(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicStar.color.r = g_MagicStar.color.g = g_MagicStar.color.b = 0x80 - effect->frame * 10;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
