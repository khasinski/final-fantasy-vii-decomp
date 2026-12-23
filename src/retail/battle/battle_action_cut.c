//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Steps of an action shared by several commands.
#include "battle/battle_private.h"

void BattleQueueCurrentActionEffect(void) {
    BattleActionQueueEntry* entry;
    BattleQueueTargetEntry* target;

    if (g_CurrentAction->animId >= 0) {
        entry = BattleActionQueueAlloc();
        entry->actorSlot = g_CurrentAction->actorSlot;
        entry->type = g_CurrentAction->queueEntryType;
        entry->animId = g_CurrentAction->animId;
        entry->actionId = g_CurrentAction->cmdIndex;
        entry->attackEffectId = g_CurrentAction->attackEffectId;
        entry->cameraId = g_CurrentAction->cameraIdSingle;
        entry->reserved4 = 0;
        target = BattleQueueTargetAlloc();
        target->targetSlot = g_CurrentAction->actorSlot;
        target->sourceSlot = g_CurrentAction->actorSlot;
        target->hurtAnimScript = 0;
        target->flags = 0;
        BattleEndQueueTargets();
    }
}

void BattleAction4xCut(void) { g_CurrentAction->sequenceLength = 4; }

void BattleActionRunScript(void) {
    s32 i;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_CurrentAction->allowedTargetsMask >> i) & 1) {
            BattleRunUnitScript(i, g_CurrentAction->relativeActionIndex, 0);
        }
    }
}

void BattleAction2xCut(void) { g_CurrentAction->sequenceLength = 2; }

void BattleActionPoisonTick(void) {
    g_CurrentAction->elements = ELEMENT_POISON;
    g_CurrentAction->power = 1;
    g_CurrentAction->targetFlags = 0;
    if (!((g_BattleData.unitPresentMask >> g_CurrentAction->actorSlot) & 1)) {
        g_CurrentAction->animId = -1;
    }
}
