//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut2DomeEffect;

extern Vahamut2DomeEffect g_BattleEffectSlots[];

void MagicDrawFlareDome(void) {
    Vahamut2DomeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    if (frame < 15) {
        g_MagicDomeModel.color = 0;
    } else {
        frame -= 15;
        if (frame < 30) {
            g_MagicDomeModel.color = (frame << 12) / 30;
        } else {
            slot->state = -1;
            return;
        }
    }

    CompMatrix(&g_MagicView, &g_MagicDomeMat, &g_MagicDomeWork->mat);
    SetRotMatrix(&g_MagicDomeWork->mat);
    SetTransMatrix(&g_MagicDomeWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDomeModel, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
