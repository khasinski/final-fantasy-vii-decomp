//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} TuponGlobeEffect;

extern TuponGlobeEffect g_BattleEffectSlots[];

void MagicDrawSpinGlobe(void) {
    TuponGlobeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    CompMatrix(&g_MagicView, &g_MagicGlobeMat, g_MagicGlobeWork);
    SetRotMatrix(g_MagicGlobeWork);
    SetTransMatrix(g_MagicGlobeWork);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlobeModel, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 120) {
            slot->state = -1;
        } else {
            RotMatrixY(0x10, &g_MagicGlobeMat);
        }
    }
}
