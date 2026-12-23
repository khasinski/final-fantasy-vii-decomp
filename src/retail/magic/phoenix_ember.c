//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

extern SpriteRenderDesc g_MagicEmber;

// Drifts slower and slower and then fades.
void MagicDrawEmber(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        *(u32*)&g_MagicEmber.color = 0x2E808080;
    } else if ((frame -= 10) < 5) {
        g_MagicEmber.color.r = g_MagicEmber.color.g = g_MagicEmber.color.b = -(frame * 128) / 5 + 128;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicSetSpriteMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicEmber, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy += effect->velocity.vy;
        effect->velocity.vy = effect->velocity.vy * 13 >> 4;
    }
}
