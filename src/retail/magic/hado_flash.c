//! PSYQ=3.3 CC1=2.6.3
#include "energy.h"

#define FLASH_FRAMES 10
#define FULL_LEVEL 4

extern SpriteRenderDesc g_MagicFlash;

// The flash where the beam leaves the caster: it flickers, shrinks and fades in its last frames.
void MagicDrawFlash(void) {
    MagicEnergyEffect* effect = CURRENT_EFFECT;
    s16 level;

    if (effect->frame < FLASH_FRAMES - FULL_LEVEL) {
        level = FULL_LEVEL;
    } else {
        level = FLASH_FRAMES - effect->frame;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)(0x3000 - effect->frame * 600), 0);
    g_MagicFlash.frameIndex = effect->frame % 2;
    g_MagicFlash.color.r = g_MagicFlash.color.g = g_MagicFlash.color.b = level << 5;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
