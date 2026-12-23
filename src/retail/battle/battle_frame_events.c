//! PSYQ=3.6 CC1=2.7.2 COMM=true
// Events of the battle clock and the queue of messages.
#include "battle_work.h"

extern const u8 g_StatusBitTable[16];

s32 BattleSetOrGetBacklogState(s32 state);
s32 BattleUnitGetManipulatorSlot(s32 unitSlot);
void BattleTurnOrderRemove(s32 unitSlot);
void BattleAddUnitReservedItem(s16 unitSlot, s16 itemId);
void BattleTurnOrderAdd(s32 unitSlot);
s32 BattleAddMessageToStringBuffer(u8* src, u16* args);
void BattleEnableLimitToPlayerWithoutSpeed(s32 unitSlot);
void BattleEnableEnemySkill(s32 unitSlot, s32 magicId);

void BattleSetPartyScriptOverride(s32 charId, s32 scriptIndex) { g_BattlePartyScriptOverride[charId] = scriptIndex; }

u16 BattleGetItemFromSlot(s32 itemIndex) {
    u16 itemId = 0xFFFF;

    if (g_BattleItemList[itemIndex].count != 0) {
        g_BattleItemList[itemIndex].count--;
        itemId = g_BattleItemList[itemIndex].id;
        if (g_BattleItemList[itemIndex].count == 0) {
            g_BattleItemList[itemIndex].id = 0xFFFF;
            g_BattleItemList[itemIndex].restrictionMask = ITEM_RESTRICT_BATTLE | ITEM_RESTRICT_THROW;
        }
        g_BattleItemListDirty = -1;
    }
    return itemId;
}

// Empties the ATB gauge and clears the turn-ready bit of the unit in control of unitSlot:
// its manipulator if it is a manipulated enemy, otherwise unitSlot itself.
void BattleUnitResetAtbGauge(s32 unitSlot, s32 param) {
    unitSlot = BattleUnitGetManipulatorSlot(unitSlot);
    g_BattleWork.turn[unitSlot].atbGauge = 0;
    g_BattleWork.turnReadyUnitMask &= ~(1 << unitSlot);
}

void BattleUnitCloseCommandMenu(s32 unitSlot, s32 param) { BattleTurnOrderRemove(unitSlot); }

void BattleEnableLimitToPlayerResettingBar(s32 unitSlot, s32 param) {
    if (unitSlot < NUM_PARTY) {
        BattleEnableLimitToPlayerWithoutSpeed(unitSlot);
        g_ActiveCharacters[unitSlot].limitGauge = 0;
        g_BattleData.limitReadyMask &= ~(1 << unitSlot);
    }
}

void BattleUnitChkClearActiveTurn(s32 unitSlot, s32 param) {
    BattleTurnOrderRemove(unitSlot);
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        if (g_BattleWork.turn[unitSlot].atbGauge == 0xFFFF) {
            BattleTurnOrderAdd(unitSlot);
            return;
        }
        g_BattleWork.activeUnitCmdMask &= ~(1 << unitSlot);
    }
}

void BattleUnitSetCtrlState(s32 unitSlot, s32 limitParam) {
    BattleUnitResetAtbGauge(unitSlot, limitParam);
    BattleEnableLimitToPlayerResettingBar(unitSlot, limitParam);
    BattleTurnOrderRemove(unitSlot);
    g_BattleWork.activeUnitCmdMask &= ~(1 << unitSlot);
    g_BattleWork.disabledUnitMask &= ~(1 << unitSlot);
}

// An item stolen, got by Morph, or given back by a defeated enemy
void BattleReceiveItem(s32 unitSlot, s32 itemId) { BattleAddUnitReservedItem(BATTLE_UNIT_NONE, itemId); }

void BattleUnitResetTurn(s32 unitSlot, s32 param) {
    BattleUnitResetAtbGauge(unitSlot, param);
    BattleTurnOrderRemove(unitSlot);
    g_BattleWork.activeUnitCmdMask &= ~(1 << unitSlot);
}

void BattleUnitSetBacklogState(s32 unitSlot, s32 param) { BattleSetOrGetBacklogState(param); }

void BattleUnitEnableBerserkToad(s32 unitSlot, s32 param) {
    BattleTurnOrderRemove(unitSlot);
    g_BattleWork.disabledUnitMask |= 1 << unitSlot;
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        BattleQueuePendingAction(unitSlot, BattleGetAttackCommandId(unitSlot), 0, 0);
    }
}

void BattleUnitClrDisabledTurn(s32 unitSlot, s32 param) { g_BattleWork.disabledUnitMask &= ~(1 << unitSlot); }

void BattleUnitSetManipulated(s32 unitSlot, s32 isManipulated) {
    if (isManipulated) {
        BattleUnitSetCtrlState(unitSlot, isManipulated);
        g_BattleWork.manipulatedUnitMask |= 1 << unitSlot;
        return;
    }

    g_BattleWork.manipulatedUnitMask &= ~(1 << unitSlot);
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        BattleTurnOrderRemove(unitSlot);
        BattleQueuePendingAction(unitSlot, -1, 0, 0);
    }
}

// Takes one random item from the battle inventory and queues it as stolen by the given unit
// Does nothing if player has no eligible items to steal
void BattleUnitStealRndPartyItem(s32 unitSlot, s32 param) {
    s32 count = 0;
    u16 itemId = 0xFFFF;
    s32 n;
    s32 i;

    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        if (g_BattleItemList[i].id != 0xFFFF && !(g_BattleItemList[i].restrictionMask & ITEM_RESTRICT_SELL)) {
            count++;
        }
    }

    if (count == 0) {
        return;
    }

    // Walk the eligible list and pick the n-th item
    n = g_BattleWork.frameRnd % count;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        if (g_BattleItemList[i].id != 0xFFFF && !(g_BattleItemList[i].restrictionMask & ITEM_RESTRICT_SELL) &&
            --n < 0) {
            itemId = BattleGetItemFromSlot(i);
            break;
        }
    }

    if (itemId != 0xFFFF) {
        BattleQueueEvent(EVENT_QUEUE_FRAME, unitSlot, FRAME_EVENT_ITEM_STOLEN, itemId);
    }
}

void BattleUnitAddMenuListFlags(s32 unitSlot, s32 menuListFlags) {
    g_BattleWork.turn[unitSlot].menuListFlags |= menuListFlags;
}

void BattleUnitAddEnemySkill(s32 unitSlot, s32 param) {
    BattleEnableEnemySkill(unitSlot, param);
    g_BattleWork.turn[unitSlot].menuListFlags |= MENU_LIST_DIRTY_COMMAND | MENU_LIST_DIRTY_ENEMY_SKILL;
}

void BattleUnitFlushEnemyTurnMasks(s32 unitSlot, s32 param) {
    g_BattleWork.disabledUnitMask &= ~ENEMY_TEAM_MASK;
    g_BattleWork.manipulatedUnitMask &= ~ENEMY_TEAM_MASK;
    g_BattleWork.activeUnitCmdMask &= ~ENEMY_TEAM_MASK;
    g_BattleWork.turnReadyUnitMask &= ~ENEMY_TEAM_MASK;
}

void BattleTurnSchedUpdateParty(s32 unitSlot, s32 param) {
    s32 i;
    u32 readyMask;
    u16 pending;

    for (i = 0; i < NUM_PARTY; i++) {
        if (!((g_BattleWork.disabledUnitMask >> i) & 1)) {
            readyMask = g_BattleWork.turnReadyUnitMask;
            pending = readyMask;

            if ((pending >> i) & 1) {
                g_BattleWork.turnReadyUnitMask = pending & ~(1 << i);
                g_BattleWork.activeUnitCmdMask |= 1 << i;
            }
        }
    }
}

void BattleSearchAndRemoveItemFromSlot(s32 unitSlot, s32 itemId) {
    s32 i;

    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        if (g_BattleItemList[i].id == itemId) {
            if (!(g_BattleItemList[i].restrictionMask & (ITEM_RESTRICT_SELL | ITEM_RESTRICT_THROW))) {
                BattleGetItemFromSlot(i);
            }
            return;
        }
    }
}

void BattleFrameEventNop(void) {}

void BattleSetLimitBreakStringToDisplay(s32 unitSlot, s32 param) {
    s16 msgArgs = g_BattleData.actors[unitSlot].charId;
    u8* text = SysGetKernBattleTextPtr(BATTLE_TEXT_LIMIT_BREAK);

    g_BattleWork.lucky7777StringID = BATTLE_STRING(BattleAddMessageToStringBuffer(text, &msgArgs));
    g_BattleWork.lucky7777ActionParam = 15;
}

void BattleUnitSetStolenItem(s32 unitSlot, s32 itemId) {
    BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_ITEM_STOLEN_TEXT, itemId);
    g_BattleState.combatant[unitSlot].stolenItem = itemId;
}

void BattleClearStatusBit(s32 unitSlot, s32 param) {
    u32 mask = ~(1 << g_StatusBitTable[param]);
    g_BattleState.combatant[unitSlot].status &= mask;
}

void BattleExpireDeathSentence(s32 unitSlot, s32 param) {
    BattleQueueImmediateAction(unitSlot, PRIORITY_FOLLOW_UP, CMD_MAGIC, ATTACK_ID_DEATH_SENTENCE, 0);
}

void BattleChangeSlownumbToPetrify(s32 unitSlot, s32 param) {
    if (g_BattleState.combatant[unitSlot].status & STATUS_SLOW_NUMB) {
        g_BattleState.combatant[unitSlot].status &= ~STATUS_SLOW_NUMB;
        g_BattleState.combatant[unitSlot].status |= STATUS_PETRIFY;
    }
}

void BattleTickPoison(s32 unitSlot, s32 param) {
    if (g_BattleState.combatant[unitSlot].status & STATUS_POISON) {
        g_BattleWork.turn[unitSlot].statusTimers[TIMER_POISON] = 10;
        BattleQueueImmediateAction(unitSlot, PRIORITY_FOLLOW_UP, CMD_POISON_TICK, 0, 0);
    }
}

void BattleStatusTimerNop(void) {}

void BattleMainEventNop(void) {}

void BattleHudResetLimit(s32 unitSlot, s32 param) {
    if (unitSlot < NUM_PARTY) {
        g_BattleWork.party[unitSlot].limitBarUI = 0;
        g_BattleWork.party[unitSlot].limitBar = 0;
        BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_RESET_LIMIT, 0);
    }
}

void BattleUnitQueueEnemySkill(s32 unitSlot, s32 param) {
    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_ENEMY_SKILL, param);
}

void BattleRemovePlayersFromBattle(s32 unitSlot, s32 mask) {
    s32 i;
    s32 j;

    for (i = 0; i < NUM_PARTY; i++) {
        s32 bit = 1 << i;
        if (!(mask & bit)) {
            continue;
        }

        g_BattleState.presentMask &= ~bit;
        g_BattleState.playerUnitMask &= ~bit;

        Savemap.partyID[i] = -1;

        g_BattleData.actors[i].charId = -1;
        g_BattleState.combatant[i].actorId = -1;
        g_BattleState.combatant[i].formationIndex = -1;
        g_BattleState.combatant[i].status = 0;
        g_BattleState.combatant[i].stateFlags = 0;
        g_BattleWork.turn[i].hpChangeRate = 0;

        for (j = 0; j < NUM_STATUS_TIMERS; j++) {
            g_BattleWork.turn[i].statusTimers[j] = 0;
        }

        for (j = 0; j < LEN(g_BattleWork.actionQueue); j++) {
            if (g_BattleWork.actionQueue[j].unitSlot == i) {
                g_BattleWork.actionQueue[j].unitSlot = -1;
            }
        }

        BattleUnitCalcSpeed(i);
        BattleReleaseUnitReservedItems(i);
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_RESET_TURN, 0);
    }
}

void BattleSetItemWasStolenStringToDisplay(s32 unitSlot, s32 itemId) {
    s16 msgArgs = itemId;
    BattleAddStringToDisplay(unitSlot, BATTLE_TEXT_ITEM_STOLEN, 1, &msgArgs);
}

void BattleUnitQueueMenuListFlags(s32 unitSlot, s32 param) {
    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_MENU_LIST_FLAGS, param);
}

void BattleUnitMarkSensed(s32 unitSlot, s32 param) { g_BattleWork.turn[unitSlot].miscFlags |= BATTLE_MISC_SENSED; }

void BattleUnitPlayAttackEffect(s32 unitSlot, s32 param) {
    BattleQueueEffect(unitSlot, ANIM_SELF_EFFECT, CMD_MAGIC, g_AttackTable[param].attackEffectID, 0,
                      TARGET_ENTRY_HIT | TARGET_ENTRY_STATUS, g_BattleState.combatant[unitSlot].status);
}

void BattleUnitSetMenuMaxHpMp(s32 unitSlot, s32 param) {
    if (unitSlot < NUM_PARTY) {
        if (param != 0) {
            g_ActiveCharacters[unitSlot].baseHp = g_BattleState.combatant[unitSlot].maxHP;
            g_ActiveCharacters[unitSlot].baseMp = g_BattleState.combatant[unitSlot].maxMP;
        } else {
            g_ActiveCharacters[unitSlot].baseHp = g_BattleWork.party[unitSlot].maxHP;
            g_ActiveCharacters[unitSlot].baseMp = g_BattleWork.party[unitSlot].maxMP;
        }
    }
}

void BattleMainEventLastNop(void) {}

s32 BattleGetNextEventQueueIndex(s32 index) { return (index + 1) & (BATTLE_EVENT_QUEUE_SIZE - 1); }
