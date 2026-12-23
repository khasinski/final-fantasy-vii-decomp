//! PSYQ=3.3 CC1=2.6.3
#include "goblinp.h"

extern SpriteRenderDesc g_MagicStar;

// Seen for two frames, the second time at half the size.
void MagicDrawStar(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    s16 size;

    if (effect->frame != 0) {
        size = effect->size >> 1;
    } else {
        size = effect->size;
    }
    BattleSetBillboardMatrix(&effect->pos, size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->kind == 2 || effect->kind == 5) {
            if (effect->frame != 0) {
                BattleFixedPointRampReconfigure(1);
            } else {
                BattleFixedPointRampInit(1);
            }
        }
        effect->frame++;
    }
}
