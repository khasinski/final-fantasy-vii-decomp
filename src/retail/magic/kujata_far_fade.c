//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    CVECTOR startColor;
    CVECTOR endColor;
    s16 t;
    s16 step;
    s16 pad10[8];
} KujataColorLerpEffect;

extern KujataColorLerpEffect g_BattleEffectSlots[];

// Moves the far colour of the stage to another one: see MagicStartColorLerp.
void MagicUpdateColorLerp(void) {
    KujataColorLerpEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    CVECTOR color;

    if (g_BattlePaused) {
        return;
    }
    slot->t += slot->step;
    if (slot->t >= 0x1000) {
        slot->t = 0x1000;
        slot->state = -1;
    }
    SetFarColor(slot->endColor.r, slot->endColor.g, slot->endColor.b);
    DpqColor(&slot->startColor, slot->t, &color);
    g_BattleStageFarColor.r = color.r;
    g_BattleStageFarColor.g = color.g;
    g_BattleStageFarColor.b = color.b;
}
