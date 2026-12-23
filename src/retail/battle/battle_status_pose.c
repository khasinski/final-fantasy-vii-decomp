//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Status changes that reset the pose.
#include "battle_work.h"

void BattlePostChangeManipulate(s32 unitSlot, s32 statusBit, s32 gained) {
    s32 i;

    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_MANIPULATE, gained);
    if (gained != 0) {
        BattleClearFocusedActor(unitSlot);
        return;
    }
    for (i = 0; i < LEN(g_BattleWork.party); i++) {
        if (g_BattleWork.party[i].manipulatedSlot == unitSlot) {
            g_BattleWork.party[i].manipulatedSlot = 0;
            BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_CHECK_TURN, 0);
        }
    }
    BattleInitUnitAction(unitSlot);
}

void BattlePostResetPose(s32 unitSlot, s32 statusBit, s32 gained) { BattleInitUnitAction(unitSlot); }
