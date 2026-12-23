//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Status changes that recompute the speed.
#include "battle_work.h"

s32 BattleStatusBitToTimerIndex(s32 statusBit);

void BattleUnitClearStatusTimer(s32 unitSlot, s32 statusBit, s32 gained) {
    // The statuses with their own pose
    const s32 poseTimers = 1 << TIMER_STOP | 1 << TIMER_PARALYSIS | 1 << TIMER_SLOW_NUMB | 1 << TIMER_SLEEP |
                           1 << TIMER_REGEN | 1 << TIMER_SHIELD | 1 << TIMER_PEERLESS;
    s32 index = BattleStatusBitToTimerIndex(statusBit);
    if (index >= 0) {
        g_BattleWork.turn[unitSlot].statusTimers[index] = 0;
        if ((poseTimers >> index) & 1) {
            BattleInitUnitAction(unitSlot);
        }
    }
}

void BattlePostChangeSpeed(s32 unitSlot, s32 statusBit, s32 gained) { BattleUnitCalcSpeed(unitSlot); }
