//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct SatanWaitSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} SatanWaitSlot;

extern SatanWaitSlot g_BattleEffectSlots[];
extern u32 g_MagicSatanFlags;

void MagicSatanWaitFlag(void) {
    SatanWaitSlot* slot;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (g_MagicSatanFlags & 2) {
            slot->state = -1;
        }
        slot->frame++;
    }
}
