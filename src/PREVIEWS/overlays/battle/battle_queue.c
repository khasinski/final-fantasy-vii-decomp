//! PSYQ=3.3 CC1=2.7.2 COMM=true
// Fills g_BattleActionQueue, what the actors do on the screen, for the action being worked out.
#include "battle/battle_private.h"

s32 g_BattleActionQueueTargIndex;
s32 g_BattleImpactIndex;
s32 g_BattleSavedActionQueueIndex;
s32 g_BattleSavedActionQueueTargIndex;
s32 g_BattleActionQueueIndex;

// Finds the queued spell in the actor's magic, summon or enemy skill list
void BattleSetEnabledMagicIndex(s32 unitSlot) {
    s32 unused[1]; // the original has a stack frame that nothing uses
    s32 first = 0;
    s32 count = 0;
    s32 i;
    MagicRecord* magic = g_ActiveCharacters[unitSlot].enabledMagic;

    switch (g_CurrentAction->queuedCmdIndex) {
    case CMD_MAGIC:
    case CMD_W_MAGIC:
        count = NUM_MAGICS;
        break;
    case CMD_SUMMON:
    case CMD_W_SUMMON:
        first = NUM_MAGICS;
        count = NUM_SUMMONS;
        break;
    case CMD_ENEMY_SKILL:
        first = NUM_MAGICS + NUM_SUMMONS;
        count = NUM_ENEMY_SKILLS;
        break;
    }
    if (count) {
        for (i = 0; i < count; i++) {
            if (magic[i + first].id == g_CurrentAction->relativeActionIndex) {
                g_CurrentAction->enabledMagicIndex = i + first;
                return;
            }
        }
    }
}

void BattleQueueActorAnim(s32 animId) {
    BattleQueueEffect(g_CurrentAction->actorSlot, animId, g_CurrentAction->cmdIndex, g_CurrentAction->attackEffectId,
                      g_CurrentAction->displayActionIndex, 0, 0);
}

const u8 g_BattlePartyHurtAnims[5] = {5, 6, 7, 18, 15};

s32 BattleGetHurtAnimScript(void) {
    if (g_CurrentAction->targetSlot >= NUM_PARTY) {
        return g_BattleState.combatant[g_CurrentAction->targetSlot].hurtActionId;
    }
    return g_BattlePartyHurtAnims[g_CurrentAction->impactAnimId];
}

void BattleAddSequenceAction(s32 actionIndex) {
    s32 i;

    for (i = 0; i < LEN(g_CurrentAction->sequenceActions); i++) {
        if (g_CurrentAction->sequenceActions[i] == 0xFF) {
            g_CurrentAction->sequenceActions[i] = actionIndex;
            return;
        }
    }
}

// Attempts to morph the enemy; does nothing if target cannot be morphed
void BattleMorphEnemy(void) {
    s32 enemyTypeIndex;
    u16 morphItem;

    if (g_CurrentAction->targetSlot < START_ENEMY ||
        g_BattleWork.turn[g_CurrentAction->targetSlot].miscFlags & BATTLE_MISC_MORPHED) {
        return;
    }

    enemyTypeIndex = g_BattleData.activeEncounter.formation[g_CurrentAction->targetSlot - START_ENEMY].enemyTypeIndex;
    morphItem = g_BattleWork.enemy[enemyTypeIndex].morphItem;
    if (morphItem == 0xFFFF) {
        return;
    }

    if (g_BattleData.actors[g_CurrentAction->targetSlot].deathType < DEATH_BOSS) {
        g_BattleData.actors[g_CurrentAction->targetSlot].deathType = DEATH_MORPH;
    }

    BattleQueueEvent(EVENT_QUEUE_VSYNC, g_CurrentAction->actorSlot, VSYNC_EVENT_RECEIVE_ITEM, morphItem);
    BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_MORPH_ITEM, 1, &morphItem);

    g_BattleWork.turn[g_CurrentAction->targetSlot].miscFlags |= BATTLE_MISC_MORPHED;
}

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

BattleQueueTargetEntry* BattleQueueTargetAlloc(void) {
    BattleQueueTargetEntry* entry = &g_BattleQueueTargets[g_BattleActionQueueTargIndex];
    entry->extraDataIndex = -1;
    if (g_BattleActionQueueTargIndex < LEN(g_BattleQueueTargets)) {
        g_BattleActionQueueTargIndex++;
    } else {
        SysSetEngineErrorCode(BATTLE_ERROR_QUEUE_FULL);
    }
    return entry;
}

void BattleDropSupersededQueuedActions(void) {
    s32 lastKillRecord[NUM_BATTLE_ACTOR];
    s32 i;
    s32 targetSlot;
    s32 prev;
    s32 none;

    none = -1;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        lastKillRecord[i] = none;
    }
    for (i = 0; i < g_BattleActionQueueTargIndex; i++) {
        targetSlot = g_BattleQueueTargets[i].targetSlot;
        if (targetSlot != -1 && (g_BattleQueueTargets[i].flags & TARGET_ENTRY_KILL)) {
            prev = lastKillRecord[targetSlot];
            if (prev != -1) {
                g_BattleQueueTargets[prev].flags &= ~TARGET_ENTRY_KILL;
            }
            lastKillRecord[targetSlot] = i;
        }
    }
}

BattleImpactData* BattleAllocImpactData(BattleQueueTargetEntry* entry) {
    BattleImpactData* impact = &g_BattleImpacts[g_BattleImpactIndex];

    entry->extraDataIndex = g_BattleImpactIndex;
    impact->targetSlot = entry->targetSlot;
    impact->currentHp = -1;
    impact->currentMp = -1;
    g_BattleImpactIndex = (g_BattleImpactIndex + 1) & (LEN(g_BattleImpacts) - 1);
    return impact;
}

void BattleEndQueueTargets(void) {
    BattleQueueTargetEntry* entry = BattleQueueTargetAlloc();
    entry->targetSlot = -1;
}

void BattleActionQueueAdd(s32 unitSlot, s32 type, s32 animId, s32 param) {
    BattleActionQueueEntry* entry = BattleActionQueueAlloc();
    entry->actorSlot = unitSlot;
    entry->type = type;
    entry->animId = animId;
    entry->param = param;
    entry->cameraId = CAM_SCRIPT_IDLE;
    entry->targetIndex = -1;
}

void BattleSetLastMsgTimeAndSfx(s32 msgDisplayTime, s32 playSfx) {
    if (g_BattleActionQueueIndex != 0) {
        BattleActionQueueEntry* entry = &g_BattleActionQueue[g_BattleActionQueueIndex - 1];
        entry->actionId = msgDisplayTime;
        entry->attackEffectId = playSfx;
    }
}

void BattleClearLastEntryCamera(void) {
    if (g_BattleActionQueueIndex != 0) {
        g_BattleActionQueue[g_BattleActionQueueIndex - 1].cameraId = CAM_SCRIPT_IDLE;
    }
}

void BattleActionQueueReset(void) {
    g_BattleActionQueueIndex = 0;
    g_BattleActionQueueTargIndex = 0;
    g_BattleActionQueue[0].actorSlot = -1;
}

// unused
static void BattleActionQueueDropLast(void) {
    if (g_BattleActionQueueIndex) {
        g_BattleActionQueueIndex--;
    }
}
