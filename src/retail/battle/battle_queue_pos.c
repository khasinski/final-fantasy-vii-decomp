//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Places in the queue of actions.
#include "battle/battle_private.h"

void BattleSaveActionQueuePos(void) {
    g_BattleSavedActionQueueIndex = g_BattleActionQueueIndex;
    g_BattleSavedActionQueueTargIndex = g_BattleActionQueueTargIndex;
}

void BattleRestoreActionQueuePos(void) {
    g_BattleActionQueueIndex = g_BattleSavedActionQueueIndex;
    g_BattleActionQueueTargIndex = g_BattleSavedActionQueueTargIndex;
}

BattleActionQueueEntry* BattleActionQueueAlloc(void) {
    BattleActionQueueEntry* entry = &g_BattleActionQueue[g_BattleActionQueueIndex];
    entry->actionId = 0;
    entry->attackEffectId = 0;
    entry->targetIndex = g_BattleActionQueueTargIndex;
    if (g_BattleActionQueueIndex < LEN(g_BattleActionQueue)) {
        g_BattleActionQueueIndex++;
    } else {
        SysSetEngineErrorCode(BATTLE_ERROR_QUEUE_FULL);
    }
    return entry;
}
