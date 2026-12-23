//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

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
