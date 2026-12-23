//! PSYQ=3.3 CC1=2.6.3

#include "matra.h"

void MagicDrawBlast(void) {
    MagicMatraEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicBlast.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 17) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
