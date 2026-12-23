//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Answers to dialogs and the steps that end a battle.
#include "battle/battle_private.h"

void BattleAnswerDialog(s32 isYes) { g_BattleDialogAnswer = isYes ? DIALOG_YES : DIALOG_NO; }

// Asks whether to go on in the Battle Square. Returns 1 for yes
s32 BattleRunToResultScreen(void) {
    s32 isYes;
    s32 i;

    isYes = 0;
    g_BattleDialogAnswer = 0;
    g_BattleState.setupFlags |= BATTLE_MODE_PAUSED;
    for (i = 0; i < NUM_PARTY; i++) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_CLOSE_MENU, 0);
    }
    for (i = 0; i < 4; i++) {
        BattleRunFrame();
    }
    g_BattleMenuModalWidgetId = 0x1C;
    BattleMenuWidgetOpen(-1, -1, 0x1C);
    while (g_BattleDialogAnswer == 0) {
        BattleRunFrame();
    }
    if (g_BattleDialogAnswer & DIALOG_CONFIRMED) {
        BattleHandicapApply();
        isYes = 1;
    }
    return isYes;
}

// Asks whether to leave the fight to the other party. Returns 1 for yes
s32 BattleRunEscapeSequence(void) {
    s32 isYes;
    s32 i;

    isYes = 0;
    g_BattleDialogAnswer = 0;
    g_BattleState.setupFlags |= BATTLE_MODE_PAUSED;
    for (i = 0; i < NUM_PARTY; i++) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_CLOSE_MENU, 0);
    }
    for (i = 0; i < 4; i++) {
        BattleRunFrame();
    }
    g_BattleMenuModalWidgetId = 9;
    BattleMenuWidgetOpen(-1, -1, 9);
    while (g_BattleDialogAnswer == 0) {
        BattleRunFrame();
    }
    g_BattleState.setupFlags &= ~BATTLE_MODE_PAUSED;
    for (i = 0; i < NUM_PARTY; i++) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_CHECK_TURN, 0);
    }
    if (g_BattleDialogAnswer & DIALOG_CONFIRMED) {
        isYes = 1;
    }
    return isYes;
}

s32 BattleIsSceneBusy(void) {
    s32 isBusy;

    isBusy = 1;
    if (g_BattlePhase > 3 && g_BattlePhase < 6 && !(g_BattleWaitFlags & 1)) {
        if (g_BattleMenuLocked) {
            isBusy = 1;
        } else {
            isBusy = 0;
        }
    }
    return isBusy;
}

void BattleGiveApToEquippedMateria(s16 partyId, u16 ap) { SysGiveApToEquippedMateria(partyId, ap); }

// Waits until the messages on the screen are gone
void BattleActionWaitMessages(void) {
    while (g_BattleWaitFlags & 2) {
        BattleQueue1Execute();
    }
}

u8 BattleSetModelRootBone(s32 unitSlot, s32 boneIndex) {
    if (boneIndex != -1) {
        g_BattleModels[unitSlot].boneIndices[0] = boneIndex;
    }
    return g_BattleModels[unitSlot].boneIndices[0];
}

void BattleUnusedNop(void) {}
