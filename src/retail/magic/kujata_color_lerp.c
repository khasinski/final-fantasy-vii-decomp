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

void MagicStartColorLerp(CVECTOR* target, s32 frames) {
    KujataColorLerpEffect* slot = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateColorLerp)];
    s32 step = 0x1000 / frames;

    slot->startColor.r = g_BattleStageFarColor.r;
    slot->startColor.g = g_BattleStageFarColor.g;
    slot->startColor.b = g_BattleStageFarColor.b;
    slot->endColor = *target;
    slot->t = 0;
    slot->step = step;
}
