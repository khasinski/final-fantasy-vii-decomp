//! PSYQ=3.3 CC1=2.6.3
#include "escape.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad[14];
} EscapeEffectSlot;

extern EscapeEffectSlot g_BattleEffectSlots[];

void MagicHideModels(void) {
    EscapeEffectSlot* slot = CURRENT_EFFECT;
    s32 i;

    g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
    for (i = 0; i < 10; i++) {
        g_BattleModels[i].specialFlags |= BATTLE_MODEL_INACTIVE;
    }
    slot->startFrame = EFFECT_DONE;
}

void MagicStart(void) {
    MagicInitEscape();
    MagicCopyScreen();
    BattleEffectRegister(MagicUpdateEscape);
    BattleEffectRegister(MagicHideModels);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x5D);
}
