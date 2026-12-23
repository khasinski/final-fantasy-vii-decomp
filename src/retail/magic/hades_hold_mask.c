//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesHoldSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} HadesHoldSlot;

extern HadesHoldSlot g_BattleEffectSlots[];
extern s16 g_BattleSennkokuTargetMask;

void MagicHadesHoldTargetMask(void) {
    HadesHoldSlot* slot;

    g_BattleSennkokuTargetMask = 0x140;
    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        slot->frame++;
    }
}
