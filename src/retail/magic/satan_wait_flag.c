//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

typedef struct SatanWaitSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} SatanWaitSlot;

extern SatanWaitSlot g_BattleEffectSlots[];

// Lives until the camera has come to its end.
void MagicSatanWaitFlag(void) {
    SatanWaitSlot* slot;

    if (g_BattlePaused == 0) {
        slot = CURRENT_EFFECT;
        if (g_MagicFlags & SCENE_LEAVE) {
            slot->state = -1;
        }
        slot->frame++;
    }
}
