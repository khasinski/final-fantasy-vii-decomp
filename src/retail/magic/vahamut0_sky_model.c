//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

void MagicDrawSkyModel(void) {
    Vahamut0Effect* effect = CURRENT_EFFECT;

    MulMatrix0(&g_MagicView, &g_MagicSkyMat, g_MagicSkyWork);
    ScaleMatrixL(g_MagicSkyWork, &g_MagicSkyScale);
    SetRotMatrix(g_MagicSkyWork);
    SetTransMatrix(&g_MagicSkyMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSkyModel, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 550) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
