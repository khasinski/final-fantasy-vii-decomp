//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

// The flash in the middle of the battlefield when the blast lands.
void MagicDrawHitFlash(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < 5) {
        g_MagicHitFlashModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 10) {
            t = (frame << 12) / 10;
            g_MagicHitFlashModel.color = t;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    t = (effect->frame << 12) / 15;
    MagicSetSpriteMatrix(&g_MagicHitFlashPos, (s16)t, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicHitFlashModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
