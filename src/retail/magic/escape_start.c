//! PSYQ=3.3 CC1=2.6.3
#include "escape.h"

typedef struct EscapeEffectSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} EscapeEffectSlot;

extern EscapeEffectSlot g_BattleEffectSlots[];

void MagicEscapeHideModels(void) {
    EscapeEffectSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 i;

    g_BattleStageHideFlags |= 7;
    for (i = 0; i < 10; i++) {
        g_BattleModels[i].specialFlags |= 2;
    }
    slot->state = -1;
}

void MagicStart(void) {
    MagicEscapeInit();
    MagicEscapeCopyScreen();
    BattleEffectRegister(MagicEscapeTick);
    BattleEffectRegister(MagicEscapeHideModels);
    BattleAkaoCommand(0x20, 0x40, 0x5D);
}
