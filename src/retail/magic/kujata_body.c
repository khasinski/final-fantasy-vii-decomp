//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} KujataBodyEffect;

extern KujataBodyEffect g_BattleEffectSlots[];

void MagicStepKujataRamp(void) {
    KujataBodyEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (!g_BattlePaused) {
        if (slot->frame == 0) {
            BattleFixedPointRampInit(7);
        }
        if (slot->frame == 12) {
            BattleFixedPointRampReconfigure(10);
            slot->state = -1;
        }
        slot->frame++;
    }
}

void MagicDrawKujataBody(void) {
    KujataBodyEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    CompMatrix(&g_MagicView, &g_MagicBodyMat, g_MagicBodyWork);
    SetRotMatrix(g_MagicBodyWork);
    SetTransMatrix(g_MagicBodyWork);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBodyModel, g_cDb->otShadow, 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 105) {
            slot->state = -1;
        }
    }
}
