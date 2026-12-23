//! PSYQ=3.3 CC1=2.6.3
#include "lgirl.h"

extern SpriteRenderDesc g_MagicGlow;

// Only a translucent picture can fade.
void MagicDrawGlow(void) {
    MagicGirlEffect* effect = CURRENT_EFFECT;
    s32 translucent;
    s32 level;
    s32 count;
    s32 i;

    if (effect->frame < 8) {
        g_MagicGlow.color.cd = 0x2E;
        translucent = 1;
        level = effect->frame * 16;
    } else if (effect->frame >= 42) {
        g_MagicGlow.color.cd = 0x2E;
        translucent = 1;
        level = -0x80 - (effect->frame - 42) * 16;
    } else {
        g_MagicGlow.color.cd = 0x2C;
        translucent = 0;
        level = 0x80;
    }
    g_MagicGlow.color.r = g_MagicGlow.color.g = g_MagicGlow.color.b = level;
    count = g_MagicPicture.partCount;
    for (i = 0; i < count; i++) {
        g_MagicPicture.parts[i].translucent = (g_MagicPicture.parts[i].translucent & ~1) | translucent;
    }
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
