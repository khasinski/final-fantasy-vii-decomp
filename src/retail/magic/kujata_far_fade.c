//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataFarFadeSlot {
    s16 state;
    s16 frame;
    CVECTOR from;
    CVECTOR to;
    s16 t;
    s16 step;
    s16 pad[8];
} KujataFarFadeSlot;

extern KujataFarFadeSlot g_BattleEffectSlots[];

void MagicKujataFarFade(void) {
    KujataFarFadeSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    CVECTOR col;

    if (g_BattlePaused != 0) {
        return;
    }

    slot->t += slot->step;
    if (slot->t >= 0x1000) {
        slot->t = 0x1000;
        slot->state = -1;
    }

    SetFarColor(slot->to.r, slot->to.g, slot->to.b);
    DpqColor(&slot->from, slot->t, &col);
    g_BattleStageFarColor.r = col.r;
    g_BattleStageFarColor.g = col.g;
    g_BattleStageFarColor.b = col.b;
}
