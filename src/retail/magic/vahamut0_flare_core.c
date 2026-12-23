//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicDrawFlareCore(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 10) {
        g_MagicFlareModel.color = 0;
    } else {
        frame -= 10;
        if (frame < 35) {
            g_MagicFlareModel.color = (frame << 12) / 35;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    scale = (MagicEaseCamera((effect->frame << 12) / 45, 0) * 5) >> 3;
    MagicSetSpriteMatrix(&g_MagicFlarePos, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlareModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
