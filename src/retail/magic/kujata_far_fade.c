//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"



// Moves the far colour of the stage to another one: see MagicStartColorLerp.
void MagicUpdateColorLerp(void) {
    KujataColorLerpEffect* slot = (KujataColorLerpEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    CVECTOR color;

    if (g_BattlePaused) {
        return;
    }
    slot->t += slot->step;
    if (slot->t >= 0x1000) {
        slot->t = 0x1000;
        slot->state = EFFECT_DONE;
    }
    SetFarColor(slot->endColor.r, slot->endColor.g, slot->endColor.b);
    DpqColor(&slot->startColor, slot->t, &color);
    g_BattleStageFarColor.r = color.r;
    g_BattleStageFarColor.g = color.g;
    g_BattleStageFarColor.b = color.b;
}

void MagicStartColorLerp(CVECTOR* target, s32 frames) {
    KujataColorLerpEffect* slot =
        (KujataColorLerpEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateColorLerp)];
    s32 step = 0x1000 / frames;

    slot->startColor.r = g_BattleStageFarColor.r;
    slot->startColor.g = g_BattleStageFarColor.g;
    slot->startColor.b = g_BattleStageFarColor.b;
    slot->endColor = *target;
    slot->t = 0;
    slot->step = step;
}
