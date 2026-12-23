//! PSYQ=3.3 CC1=2.6.3
#include "escape.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad[14];
} EscapeEffectSlot;

extern EscapeEffectSlot g_BattleEffectSlots[];

void MagicHideModels(void) {
    EscapeEffectSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 i;

    g_BattleStageHideFlags |= 7;
    for (i = 0; i < 10; i++) {
        g_BattleModels[i].specialFlags |= 2;
    }
    slot->startFrame = EFFECT_DONE;
}

void MagicStart(void) {
    MagicInitEscape();
    MagicCopyScreen();
    BattleEffectRegister(MagicUpdateEscape);
    BattleEffectRegister(MagicHideModels);
    BattleAkaoCommand(0x20, 0x40, 0x5D);
}
