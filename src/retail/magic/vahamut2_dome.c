//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

void MagicDrawFlareDome(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 15) {
        g_MagicDomeModel.color = 0;
    } else {
        frame -= 15;
        if (frame < 30) {
            g_MagicDomeModel.color = (frame << 12) / 30;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    CompMatrix(&g_MagicView, &g_MagicDomeMat, &g_MagicDomeWork->matrix);
    SetRotMatrix(&g_MagicDomeWork->matrix);
    SetTransMatrix(&g_MagicDomeWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDomeModel, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
