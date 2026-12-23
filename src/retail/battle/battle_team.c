//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Teams and their damage bonus.
#include "battle/battle_private.h"

void BattleApplyKoAllyDmgBonus(void) {
    s32 deadUnitMulti = 1;
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleState.combatant[i].status & STATUS_DEATH) {
            deadUnitMulti += 1;
        }
    }
    g_CurrentAction->tmpDamage *= deadUnitMulti;
}

s32 BattleIsOpposingTeams(s32 firstSlot, s32 secondSlot) {
    s32 partyCount = firstSlot < START_ENEMY;

    if (secondSlot < START_ENEMY) {
        partyCount++;
    }
    return partyCount & 1;
}

s32 BattleGetRndOpponentBit(s32 unitSlot) {
    s32 teamMask = ALLY_TEAM_MASK;
    if (unitSlot < START_ENEMY) {
        teamMask = ENEMY_TEAM_MASK;
    }
    return BattleOpcodeGetRndBit(g_BattleData.targetableMask & teamMask) & 0xFFFF;
}
