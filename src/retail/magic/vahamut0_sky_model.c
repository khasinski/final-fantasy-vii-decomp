//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0SkyEffect;

extern Vahamut0SkyEffect g_BattleEffectSlots[];

void MagicDrawSkyModel(void) {
    Vahamut0SkyEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    MulMatrix0(&g_MagicView, &g_MagicSkyMat, g_MagicSkyWork);
    ScaleMatrixL(g_MagicSkyWork, &g_MagicSkyScale);
    SetRotMatrix(g_MagicSkyWork);
    SetTransMatrix(&g_MagicSkyMat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSkyModel, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 550) {
            slot->state = -1;
        }
    }
}
