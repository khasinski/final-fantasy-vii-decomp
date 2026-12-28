//! PSYQ=3.6 CC1=2.7.2 COMM=true
//! PREVIEWS,JP: PSYQ=3.3 CC1=2.7.2 COMM=true
// Battle turns. BattleFrameUpdate schedules commands, BattleActionExecute resolves them
// and BattleRunFrame plays the queued animations. BattleRunUnitScript enters the AI
// interpreter at BattleOpcodeCycle, which can schedule commands of its own.
#include "battle_version.h"
#include "battle/battle_private.h"
#include "battle/battle_random.h"
#include "battle_turn_handlers.h"

// g_BattleBacklogState
#define BACKLOG_RUNNING 1 // a turn is being carried out
#define BACKLOG_WAITING 2 // and another one is waiting

#define SCENE_ATTACK_START 256 // the ids of the scene's own attacks start here

#define SEQUENCE_ACTION_EMPTY 0xFF
#define TARGET_FLAGS_UNSET 0xFF
#define CALLBACK_SLOT_EMPTY 0xFF
#define NUM_SLOT_COMBOS 7 // excludes the assembler padding after g_BattleCaitSithSlotCombos
#define MAX_QUADRA_CASTS 8
#define NORMAL_WEAPON_POWER 16 // one full-strength physical attack

// The two high bits of the status byte select which mask to fill in BattleCurrentAction.
// Each hit gets a copy so that Absorb can reverse inflict and cure for just that target.
typedef enum {
    STATUS_INFLICT,
    STATUS_CURE,
    STATUS_TOGGLE,
    STATUS_NO_CHANGE,
} StatusChangeKind;

typedef void (*BattleEventHandler)();

extern const u8 g_StatusBitTable[16];

// Dispatch tables. Each event queue has its own callback numbers, while command
// scripts use g_BattleActionHandlers to build and execute g_CurrentAction.
void (*g_BattleUnitEventHandlers[17])() = {
    BattleUnitResetAtbGauge, BattleUnitResetLimit, BattleUnitResetAtbLimitTurn, BattleReceiveItem,
    BattleUnitCloseCommandMenu, BattleUnitResetTurn, BattleUnitChkClearActiveTurn, BattleUnitSetBacklogState,
    BattleUnitSetDisabledTurn, BattleUnitClrDisabledTurn, BattleUnitSetManipulated, BattleUnitStealRndPartyItem,
    BattleUnitAddMenuListFlags, BattleUnitAddEnemySkill, BattleUnitFlushEnemyTurnMasks, BattleTurnSchedUpdateParty,
    BattleSearchAndRemoveItemFromSlot,
};
void (*g_BattleFrameEventHandlers[3])() = {
    BattleFrameEventNop, BattleSetLimitBreakStringToDisplay, BattleUnitSetStolenItem,
};
void (*g_BattleMainEventHandlers[26])() = {
    BattleClearStatusBit, BattleClearStatusBit, BattleExpireDeathSentence, BattleChangeSlownumbToPetrify,
    BattleClearStatusBit, BattleClearStatusBit, BattleTickPoison, BattleClearStatusBit, BattleClearStatusBit,
    BattleClearStatusBit, BattleClearStatusBit, BattleClearStatusBit, BattleStatusTimerNop, BattleStatusTimerNop,
    BattleStatusTimerNop, BattleStatusTimerNop, BattleMainEventNop, BattleHudResetLimit, BattleUnitQueueEnemySkill,
    BattleRemovePlayersFromBattle, BattleSetItemWasStolenStringToDisplay, BattleUnitQueueMenuListFlags,
    BattleUnitMarkSensed, BattleUnitPlayAttackEffect, BattleUnitSetMenuMaxHpMp, BattleMainEventLastNop,
};
BattleEventHandler* g_BattleEventHandlerTables[NUM_EVENT_QUEUES] = {
    g_BattleUnitEventHandlers, g_BattleFrameEventHandlers, g_BattleMainEventHandlers,
};
void (*g_BattleActionHandlers[31])() = {
    BattleResolveMagicActionIndex, BattleResolveSummonActionIndex, BattleActionUseItem,
    BattleResolveEnemySkillActionIndex, BattleActionChangeRow, BattleActionDefend, BattleResolveLimitActionIndex,
    BattleActionResolveEnemyAttack, BattleActionShowMessage, BattleActionExecute, BattleActionSelectTargets,
    BattleActionTargetSelf, BattleActionLoadAttack, BattleActionLoadItem, BattleActionLoadWeapon,
    BattleQueueCurrentActionEffect, BattleAction4xCut, BattleActionRunScript, BattleAction2xCut,
    BattleActionPoisonTick, BattleActionWaitMessages, BattleActionEnemyDeath, BattleActionSense, BattleActionMime,
    BattleActionFlash, BattleSetupThrowAction, BattleActionManipulate, BattleActionDeathblow, BattleActionMorph,
    BattleSetupCoinThrowAction, BattleActionSetWeaponTargets,
};
// See BattleResolveCaitSithSlotsResult. 1 is the Bar
u8 g_BattleCaitSithSlotCombos[][3] = {
    {1, 1, 1},
    {0},
    {0, 0, 1},
    {2, 2, 2},
    {3, 3, 3},
    {4, 4, 4},
    {5, 5, 5},
#ifndef FF7_RETAIL
    {31, 3}, // left behind the table by the assembler, other bytes in every release
#endif
};
#define NUM_MULTI_TARGET_ANIMS 7
u8 g_BattleMultiTargetAnims[][2] = {
    {ANIM_ATTACK, ANIM_ATTACK + 1},       {ANIM_STEAL, ANIM_STEAL + 1}, {ANIM_MUG, ANIM_MUG + 1},
    {ANIM_SENSE, ANIM_SENSE + 1},         {ANIM_MORPH, ANIM_MORPH + 1}, {ANIM_DEATHBLOW, ANIM_DEATHBLOW + 1},
    {ANIM_MANIPULATE, ANIM_MANIPULATE + 1},
#ifndef FF7_RETAIL
    {67, 0}, // left behind the table too
#endif
};
// The high nibble of an attack's formula byte picks a script here. The opcodes
// index g_BattleHitFormulaJmpTbl. Opcodes 3 to 5 all call BattleUpperFunc03.
typedef enum {
    HIT_ROLL_PHYSICAL,
    HIT_ROLL_MAGICAL,
    HIT_ROLL_CRITICAL,
    HIT_ROLL_NOP_3,
    HIT_ROLL_NOP_4,
    HIT_ROLL_NOP_5,
    HIT_ROLL_MANIPULATE,
    HIT_ROLL_LEVEL,
} HitRollOpcode;

u8 g_BattleHitFormulaOpcodeStream[30] = {
    /* 0x0 */ HIT_OPCODE_DELIM,
    /* 0x1 */ HIT_ROLL_PHYSICAL, HIT_ROLL_CRITICAL, HIT_OPCODE_DELIM,
    /* 0x2 */ HIT_ROLL_MAGICAL, HIT_OPCODE_DELIM,
    /* 0x3 */ HIT_ROLL_NOP_3, HIT_OPCODE_DELIM,
    /* 0x4 */ HIT_ROLL_NOP_4, HIT_OPCODE_DELIM,
    /* 0x5 */ HIT_ROLL_NOP_5, HIT_OPCODE_DELIM,
    /* 0x6 */ HIT_ROLL_PHYSICAL, HIT_ROLL_CRITICAL, HIT_OPCODE_DELIM,
    /* 0x7 */ HIT_ROLL_MAGICAL, HIT_OPCODE_DELIM,
    /* 0x8 */ HIT_ROLL_LEVEL, HIT_OPCODE_DELIM,
    /* 0x9 */ HIT_ROLL_MANIPULATE, HIT_OPCODE_DELIM,
    /* 0xA */ HIT_ROLL_PHYSICAL, HIT_ROLL_CRITICAL, HIT_OPCODE_DELIM,
    /* 0xB */ HIT_ROLL_PHYSICAL, HIT_OPCODE_DELIM,
    /* 0xC */ HIT_OPCODE_DELIM,
    /* 0xD */ HIT_OPCODE_DELIM,
    /* 0xE */ HIT_OPCODE_DELIM,
    /* 0xF */ HIT_OPCODE_DELIM,
};

// The same high nibble also selects the flags used by BattleSetFormulaAndAttackStat.
u8 g_BattleFormulaModifierFlagsTable[16] = {
    /* 0x0 */ FORMULA_MODIFIER_FORCE_PHYSICAL,
    /* 0x1 */ FORMULA_MODIFIER_FORCE_PHYSICAL,
    /* 0x2 */ FORMULA_MODIFIER_NONE,
    /* 0x3 */ FORMULA_MODIFIER_FORCE_PHYSICAL,
    /* 0x4 */ FORMULA_MODIFIER_NONE,
    /* 0x5 */ FORMULA_MODIFIER_NONE,
    /* 0x6 */ FORMULA_MODIFIER_FORCE_PHYSICAL | FORMULA_MODIFIER_CUSTOM_DMG,
    /* 0x7 */ FORMULA_MODIFIER_CUSTOM_DMG,
    /* 0x8 */ FORMULA_MODIFIER_NONE,
    /* 0x9 */ FORMULA_MODIFIER_NONE,
    /* 0xA */ FORMULA_MODIFIER_FORCE_PHYSICAL | FORMULA_MODIFIER_SPECIAL_EFFECT,
    /* 0xB */ FORMULA_MODIFIER_FORCE_PHYSICAL,
    /* 0xC */ FORMULA_MODIFIER_NONE,
    /* 0xD */ FORMULA_MODIFIER_NONE,
    /* 0xE */ FORMULA_MODIFIER_NONE,
    /* 0xF */ FORMULA_MODIFIER_NONE,
};

// BattleSetFormulaAndAttackStat decodes the low nibble into one of two banks.
// Entries 0x12-0x17 are real no-ops. Unlike a null slot, they still run the
// before and after effects in BattleDmgFormulaRun when power is nonzero.
BattleFormula g_BattleDmgFormulaJmpTbl[32] = {
    /* 0x00 */ BattleSetDamageNone,
    /* 0x01 */ BattleSetDamageAsPhysical,
    /* 0x02 */ BattleSetDamageAsMagical,
    /* 0x03 */ BattleSetDamageFromCurrent,
    /* 0x04 */ BattleSetDamageFromMax,
    /* 0x05 */ BattleSetDamageAsCure,
    /* 0x06 */ BattleSetDamageAsFixed,
    /* 0x07 */ BattleSetDamageAsItem,
    /* 0x08 */ BattleSetDamageAsFullCure,
    /* 0x09 */ BattleSetDamageAsThrow,
    /* 0x0A */ BattleSetDamageAsCoin,
    /* 0x0B-0x0F */ 0, 0, 0, 0, 0,

    /* 0x10 */ BattleSetDamageAsCurrentHp,
    /* 0x11 */ BattleSetDamageAsMaxHpMinusCurrentHp,
    /* 0x12 */ BattleLowerFunc12,
    /* 0x13 */ BattleLowerFunc13,
    /* 0x14 */ BattleLowerFunc14,
    /* 0x15 */ BattleLowerFunc15,
    /* 0x16 */ BattleLowerFunc16,
    /* 0x17 */ BattleLowerFunc17,
    /* 0x18 */ BattleSetDamageAsDice,
    /* 0x19 */ BattleSetDamageAsNumOfEscapes,
    /* 0x1A */ BattleSetDamageAsTargetHpMinusOne,
    /* 0x1B */ BattleSetDamageAsPlayTime,
    /* 0x1C */ BattleSetDamageAsKillCount,
#ifdef AIRE_TAM_STORM_DAMAGE
    /* 0x1D */ BattleSetDamageAsMateriaCount,
#else
    /* 0x1D */ 0,
#endif
    /* 0x1E-0x1F */ 0, 0,
};

// Handler numbers shared by the gain and loss tables. Timer handlers run
// once per changed bit. All other handlers run at most once per unit.
typedef enum {
    ON_STATUS_DEATH = 0,
    ON_STATUS_REVIVE = 1,
    ON_STATUS_SPEED = 2,
    ON_STATUS_REFRESH_MENUS = 3,
    ON_STATUS_DISABLE = 4,
    ON_STATUS_ENABLE = 5,
    ON_STATUS_HP_RATE = 6,
    ON_STATUS_REFLECT = 7,
    ON_STATUS_LOSE_CONTROL = 8,
    // 9 is BattleRestoreBattleActionIfCan. Neither table selects it.
    ON_STATUS_RETURN_CONTROL = 10,
    ON_STATUS_IMPRISONED = 11,
    ON_STATUS_MANIPULATE = 12,
    ON_STATUS_START_TIMER = 13,
    ON_STATUS_CLEAR_TIMER = 14,
    ON_STATUS_SHOW = 15,
    NO_STATUS_HANDLER = 0xFF,
} StatusHandlerId;

void (*g_BattleStatusChangeHandlers[16])() = {
    BattlePostAddDeath, BattlePostRemoveDeath, BattlePostChangeSpeed, BattlePostRefreshMenus,
    BattlePostAddIncapacity, BattlePostRemoveIncapacity, BattleUnitSetHpChangeRate, BattlePostAddReflect,
    BattlePostAddConfuseBerserk, BattleRestoreBattleActionIfCan, BattlePostRemoveConfuseBerserk,
    BattlePostChangeImprisoned, BattlePostChangeManipulate, BattleUnitInitStatusTimer, BattleUnitClearStatusTimer,
    BattlePostShowStatus,
};

// In BattleStatusFlags order. Each row starts at the indicated bit index.
u8 g_BattleStatusGainHandlerIds[32] = {
    /* 0x00 */ ON_STATUS_DEATH, NO_STATUS_HANDLER, ON_STATUS_DISABLE, ON_STATUS_START_TIMER,
    /* 0x04 */ NO_STATUS_HANDLER, NO_STATUS_HANDLER, ON_STATUS_LOSE_CONTROL, ON_STATUS_REFRESH_MENUS,
    /* 0x08 */ ON_STATUS_SPEED, ON_STATUS_SPEED, ON_STATUS_DISABLE, ON_STATUS_REFRESH_MENUS,
    /* 0x0C */ NO_STATUS_HANDLER, ON_STATUS_START_TIMER, ON_STATUS_DISABLE, ON_STATUS_HP_RATE,
    /* 0x10 */ ON_STATUS_START_TIMER, ON_STATUS_START_TIMER, ON_STATUS_REFLECT, NO_STATUS_HANDLER,
    /* 0x14 */ ON_STATUS_START_TIMER, ON_STATUS_START_TIMER, ON_STATUS_MANIPULATE, ON_STATUS_LOSE_CONTROL,
    /* 0x18 */ ON_STATUS_START_TIMER, ON_STATUS_DISABLE, NO_STATUS_HANDLER, ON_STATUS_HP_RATE,
    /* 0x1C */ NO_STATUS_HANDLER, NO_STATUS_HANDLER, NO_STATUS_HANDLER, ON_STATUS_IMPRISONED,
};

u8 g_BattleStatusLossHandlerIds[32] = {
    /* 0x00 */ ON_STATUS_REVIVE, NO_STATUS_HANDLER, ON_STATUS_ENABLE, ON_STATUS_CLEAR_TIMER,
    /* 0x04 */ NO_STATUS_HANDLER, NO_STATUS_HANDLER, ON_STATUS_RETURN_CONTROL, ON_STATUS_REFRESH_MENUS,
    /* 0x08 */ ON_STATUS_SPEED, ON_STATUS_SPEED, ON_STATUS_ENABLE, ON_STATUS_REFRESH_MENUS,
    /* 0x0C */ NO_STATUS_HANDLER, ON_STATUS_CLEAR_TIMER, ON_STATUS_ENABLE, ON_STATUS_HP_RATE,
    /* 0x10 */ ON_STATUS_CLEAR_TIMER, ON_STATUS_CLEAR_TIMER, ON_STATUS_SHOW, NO_STATUS_HANDLER,
    /* 0x14 */ ON_STATUS_CLEAR_TIMER, ON_STATUS_CLEAR_TIMER, ON_STATUS_MANIPULATE, ON_STATUS_RETURN_CONTROL,
    /* 0x18 */ ON_STATUS_CLEAR_TIMER, ON_STATUS_ENABLE, NO_STATUS_HANDLER, ON_STATUS_HP_RATE,
    /* 0x1C */ NO_STATUS_HANDLER, NO_STATUS_HANDLER, NO_STATUS_HANDLER, ON_STATUS_IMPRISONED,
};

// stack header for a pushed constant, by its length in bytes minus one
s32 g_BattleOpcodeConstHeaders[3] = {WIDTH_BYTE, WIDTH_HALF, WIDTH_WORD};
BattleActionEntry g_BattlePendingActions[PENDING_ACTION_CAPACITY];
s32 g_BattlePendingActionReadIdx;
s32 g_BattlePendingActionWriteIdx;
s32 g_BattleBacklogState;
s32 g_BattleBacklogTime;
s32 g_BattleFrameCount;
volatile s32 g_BattleDialogAnswer;
ActiveCharCommandMenu g_BattleOriginalAttackCmd[NUM_PARTY];
ActiveCharCommandMenu g_BattleFallbackAttackCmd[NUM_PARTY];
s32 g_BattleIncomingItemReadIdx;
s32 g_BattleIncomingItemWriteIdx;
s16 g_BattleIncomingItemQueue[ITEM_RETURN_QUEUE_SIZE];
BattleReservedItem g_BattleReservedItems[NUM_ITEM_RESERVATIONS];
s8 g_BattleStringBuffer[2048];
u16 g_BattleStringOffsets[64];
s32 g_BattleStringBufferPos;
s32 g_BattleStringSlot;
BattleCallbackEvent g_BattleCallbackEvent[NUM_EVENT_QUEUES][BATTLE_EVENT_QUEUE_SIZE];
s32 g_BattleEventQueueReadIdx[NUM_EVENT_QUEUES];
s32 g_BattleEventQueueWriteIdx[NUM_EVENT_QUEUES];
s32 g_BattlePassFlags;
BattleTargetMask g_BattlePassTargetMasks[NUM_BATTLE_ACTOR];
BattleTargetMask g_BattleNextPassTargetMasks[NUM_BATTLE_ACTOR];
s8 g_BattleReflectTargets[12];
BattleTargetMask g_BattleReflectedMask; // permanent Reflect already used in this attack
s32 g_BattleHitFormulaOffs[LEN(g_BattleFormulaModifierFlagsTable)];
volatile s32 g_BattleTimerBufferIndex;
s32 g_BattleGlobalTimerAccum[2];
s32 g_BattleVarTimerAccum[2][NUM_BATTLE_ACTOR];
s32 g_BattleConstTimerAccum[2][NUM_BATTLE_ACTOR];
s32 g_BattleVarTimerFrac[NUM_BATTLE_ACTOR];
s32 g_BattleConstTimerFrac[NUM_BATTLE_ACTOR];
s32 g_BattleHpChangeFrac[NUM_BATTLE_ACTOR];
u8* g_BattleScript;
BattleScriptVm* g_BattleScriptVm;
s32 g_BattleScriptActionPriority;
s32 g_BattleScriptArg;
u16 g_BattleTimeStopped;
BattleItemEntry g_BattleItemList[342];
u8 g_BattleItemMenuRowCount;

static s32 BattleSetOrGetBacklogState(s32 state);
static s32 BattleIsSceneBusy(void);
static s32 BattleAskNextSquareRound(void);
static void BattleTurnOrderAdd(s32 unitSlot);

// Frames and turn scheduling
//
// In Wait and Recommended modes, two overlapping turns at command priority
// start the delay that BattleIsTimeStopped checks. Active mode skips this delay.
void BattleUpdateBacklogState(s32 isBusy) {
    s32 state;

    if (g_BattleWork.atbWaitMode != 0) {
        if (isBusy != 0) {
            if (g_BattleWork.currentQueuePriority == PRIORITY_COMMAND) {
                state = BACKLOG_RUNNING;
                if (g_BattleWork.nextOrderToExecute[PRIORITY_COMMAND] !=
                    g_BattleWork.nextOrderToAssign[PRIORITY_COMMAND]) {
                    state = BACKLOG_RUNNING | BACKLOG_WAITING;
                }
                BattleQueueEvent(EVENT_QUEUE_VSYNC, 0, VSYNC_EVENT_SET_BACKLOG, state);
            }
        } else if (BattleSetOrGetBacklogState(-1) != 0) {
            BattleQueueEvent(EVENT_QUEUE_VSYNC, 0, VSYNC_EVENT_SET_BACKLOG, 0);
        }
    }
}

// Plays the queued actions of g_BattleActionQueue and one more frame, the only one if the queue is empty
void BattleRunFrame(void) {
    s32 i;
    s32 unitSlot;

    BattleUpdateBacklogState(g_BattleActionQueueIndex);
    if (g_BattleActionQueueIndex != 0) {
        BattleActionQueueAlloc()->actorSlot = -1;
    }
    SysShowEngineError();
    for (i = 0; i < LEN(g_BattleActionQueue); i++) {
        unitSlot = g_BattleActionQueue[i].actorSlot;
        if (unitSlot == -1) {
            break;
        }
        if (unitSlot >= START_ENEMY && unitSlot < NUM_BATTLE_ACTOR) {
            g_BattleData.actors[unitSlot].idleActionId = g_BattleState.combatant[unitSlot].idleActionId;
        }
    }
    BattleQueue1Execute();
    BattleActionQueueReset();
    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleData.actors[i].idleActionId = g_BattleState.combatant[i].idleActionId;
    }
}

void BattleRunFrameIfActionQueued(void) {
    if (g_BattleActionQueueIndex) {
        BattleRunFrame();
    }
}

static void BattleClearTargetKillFlags(s32 targetSlot) {
    s32 i;

    for (i = 0; i < LEN(g_BattleQueueTargets); i++) {
        BattleQueueTargetEntry* entry = &g_BattleQueueTargets[i];
        if (entry->targetSlot == targetSlot) {
            entry->flags &= ~TARGET_ENTRY_KILL;
        }
    }
}

static void BattleReplaceTargetHurtAnim(s32 targetSlot, s32 oldAnim, s32 newAnim, s32 killOnly) {
    s32 i = 0;

    for (; i < LEN(g_BattleQueueTargets); i++) {
        BattleQueueTargetEntry* entry = &g_BattleQueueTargets[i];
        if (entry->targetSlot != targetSlot || entry->hurtAnimId != oldAnim) {
            continue;
        }
        if (killOnly != 1 || (entry->flags & TARGET_ENTRY_KILL)) {
            entry->hurtAnimId = newAnim;
        }
    }
}

// Shows a party member's HP and MP as they were right after the hit
void BattleCommitImpactHpMp(s32 targetIndex, s16 index) {
    u32 targetSlot;

    if (index < 0) {
        return;
    }

    targetSlot = g_BattleImpacts[index].targetSlot;
    if (targetSlot >= NUM_PARTY) {
        return;
    }

    if (g_BattleState.combatant[targetSlot].maxHP >= g_BattleImpacts[index].currentHp) {
        g_BattleWork.turn[targetSlot].prevHP = g_BattleImpacts[index].currentHp;
    }

    if (g_BattleState.combatant[targetSlot].maxMP >= g_BattleImpacts[index].currentMp) {
        g_BattleWork.turn[targetSlot].prevMP = g_BattleImpacts[index].currentMp;
    }
}

// Ends a round of the Battle Square: picks a random scene for the next one, saves the party's HP and MP, and then
// asks the player whether to go on. Returns 0xFFFF if there is no scene, after the eighth round or if the player stops
s32 BattleSquareSelectNextScene(void) {
    u16 result = 0xFFFF;
    s32 mask = 0;
    s32 type;
    s32 next;
    s32 i;
    s32 j;

    for (i = 0; i < LEN(g_BattleData.activeEncounter.setup.battleSquareSceneIDs); i++) {
        if (g_BattleData.activeEncounter.setup.battleSquareSceneIDs[i] != 0xFFFF) {
            mask |= 1 << i;
        }
    }

    if (!mask) {
        return result;
    }

    SysLoadYamadaFile(BATTLE_CO, (void*)BATTLE_LOAD_ADDR, NULL);
    SystemCdWaitCallback(BattleRunFrame);
    SysGzipSetDataBlock((u8*)BATTLE_LOAD_ADDR);

    while ((type = SysGzipGetType()) != 0xFFFF) {
        u8* dst = (u8*)(BATTLE_UNPACK_ADDR + type * 0x8000);
        SysGzipPackDecompressNextBlock(dst);

        if (type == 1) {
            SysLoadUncompressImg(dst);
        }
    }

    next = SysGetHighestBitNumber(SysSelectRandomBit(mask));

    for (i = 0; i < NUM_PARTY; i++) {
        s32 id = Savemap.partyID[i];

        for (j = 0; j < NUM_CHARACTERS; j++) {
            if (Savemap.party[j].char_id == id) {
                Savemap.party[j].curHP = g_BattleState.combatant[i].curHP;
                Savemap.party[j].curMP = g_BattleState.combatant[i].curMP;
                break;
            }
        }
    }

    g_BattleData.squareRoundsWon++;
    if (g_BattleData.squareRoundsWon < 8) {
        if (BattleAskNextSquareRound()) {
            result = g_BattleData.activeEncounter.setup.battleSquareSceneIDs[next];
        } else {
            g_BattleState.cycleFlags |= BATTLE_END_ESCAPED;
        }
    }
    return result;
}

// Returns the state when called with a negative number
static s32 BattleSetOrGetBacklogState(s32 state) {
    if (state >= 0) {
        g_BattleBacklogState = state;
        g_BattleBacklogTime = 0;
        return 0;
    }
    return g_BattleBacklogState;
}

static s32 BattleIsTimeStopped(void) {
    s32 isStopped = 0;
    if (g_BattleBacklogState == (BACKLOG_RUNNING | BACKLOG_WAITING)) {
        g_BattleBacklogTime += g_BattleWork.battleSpeed;
    }
    if (g_BattleWork.atbWaitMode == 2) { // Wait
        switch (g_BattleMenuModalWidgetId) {
        case WIDGET_STATUS:
        case WIDGET_ENEMY_SKILL:
        case WIDGET_ITEM:
        case WIDGET_MAGIC:
        case WIDGET_SUMMON:
        case 8: // a widget that is not used
        case WIDGET_LIMIT:
        case WIDGET_CAIT_SITH_SLOTS:
        case WIDGET_TIFA_SLOTS:
            isStopped = 1;
            break;
        }
    }
    isStopped |= BattleIsSceneBusy();
    isStopped |= (g_BattleState.setupFlags & (BATTLE_MODE_STOP_TIME | BATTLE_MODE_PAUSED)) ? 1 : 0;
    if (g_BattleBacklogTime > 0x4000) {
        isStopped = 1;
    }
    return isStopped;
}

void BattleVSyncUpdate(void) {
    const u16 escapePadKeys = PAD_L1 | PAD_R1;
    u16 padKeys = g_Pad0Keys;
    s32 i;

    BattleProcessEventQueue(EVENT_QUEUE_VSYNC);
    g_BattleTimeStopped |= 1;

    if (!BattleIsTimeStopped()) {
        g_BattleTimeStopped &= ~1;

        if (g_BattleWork.escapeCounter1 && g_BattleWork.escapeCounter1 == g_BattleWork.escapeCounter2) {
            if ((padKeys & escapePadKeys) == escapePadKeys) {
                g_BattleWork.escapeHoldTicks++;
            }

            g_BattleWork.escapeTicks++;
            g_BattleWork.escapeSubCounter += g_BattleWork.battleSpeed;

            // Each time the counter exceeds 8192, if L1+R1 were held for more than half the
            // ticks, lower escapeCounter1 (25% chance unless preemptive/side attack)
            if (g_BattleWork.escapeSubCounter > 0x2000) {
                g_BattleWork.escapeSubCounter -= 0x2000;

                if (g_BattleWork.escapeTicks < g_BattleWork.escapeHoldTicks * 2 &&
                    (g_BattleWork.frameRnd < 0x4000 || g_BattleWork.encounterType == SETUP_PREEMPTIVE ||
                     g_BattleWork.encounterType == SETUP_SIDE_ATTACK)) {
                    g_BattleWork.escapeCounter1--;
                }

                g_BattleWork.escapeTicks = 0;
                g_BattleWork.escapeHoldTicks = 0;
            }
        }

        BattleAdvanceTimers();

        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            // Only units that can act fill their gauge: present party members and AI-controlled enemies
            s32 atbFillMask =
                (g_BattleData.unitPresentMask | ENEMY_TEAM_MASK) & (g_BattleData.aiControlledMask | PARTY_TEAM_MASK);
            BattleTurnWork* turnWork;
            s32 atbIncrement;
            s32 atbGauge;

            if (!((atbFillMask >> i) & 1)) {
                continue;
            }

            turnWork = &g_BattleWork.turn[i];
            atbIncrement = turnWork->atbIncrement;
            atbGauge = turnWork->atbGauge;
            if (atbGauge == ATB_FULL) {
                continue;
            }

            if (turnWork->limitSpeedFlag & 1) {
                atbIncrement *= 4;
            }

            if ((g_BattleWork.manipulatedUnitMask >> i) & 1) {
                atbIncrement = 0;
            }

            atbGauge += atbIncrement;
            if (atbGauge > ATB_FULL) {
                atbGauge = ATB_FULL;
            }

            turnWork->atbGauge = atbGauge;
            if (atbGauge != ATB_FULL) {
                continue;
            }

            // A party member with UNIT_AI_CONTROLLED set will also meet this condition
            if (i >= NUM_PARTY || (g_BattleState.combatant[i].stateFlags & UNIT_AI_CONTROLLED)) {
                BattleQueuePendingAction(i, CMD_DEFERRED, 0, 0);
            } else if ((g_BattleWork.disabledUnitMask >> i) & 1) {
                BattleQueuePendingAction(i, BattleGetAttackCommandId(i), 0, 0);
            } else {
                BattleTurnOrderAdd(i);
                g_BattleWork.activeUnitCmdMask |= 1 << i;
            }

            turnWork->limitSpeedFlag &= ~1;
            g_BattleBacklogState |= BACKLOG_WAITING;
        }
    }

    BattleUpdatePartyGauges();

    for (i = 0; i < NUM_PARTY; i++) {
        ActiveCharacterData* charData = &g_ActiveCharacters[i];
        s32 targetGauge = g_BattleWork.party[i].limitBarUI;
        s32 curGauge = charData->limitGauge >> 8;

        // In the final duel the Limit gauge fills by itself
        if (g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY) {
            targetGauge = (g_BattleFrameCount * LIMIT_GAUGE_FULL) / g_BattleState.setupParam;
            if (targetGauge > LIMIT_GAUGE_FULL) {
                targetGauge = LIMIT_GAUGE_FULL;
            }
        }

        if (curGauge >= targetGauge) {
            continue;
        }

        curGauge += 4;
        if (curGauge > targetGauge) {
            curGauge = targetGauge;
        }

        if (curGauge == LIMIT_GAUGE_FULL) {
            BattleEnableLimitToPlayerWithSpeed(i);
            BattleQueueEvent(EVENT_QUEUE_FRAME, i, FRAME_EVENT_LIMIT_BREAK_TEXT, 0);
        }

        charData->limitGauge = curGauge << 8;
    }

    for (i = 0; i < NUM_PARTY; i++) {
        g_ActiveCharacters[i].atbGauge = g_BattleWork.turn[i].atbGauge;
    }

    BattleProcessIncomingItems();
}

// Each priority has its own wrapping byte counter. The table can reuse
// any free slot. When full, it drops the action without issuing an order.
static void BattleScheduleAction(BattleActionEntry* action) {
    s32 priority;
    s32 slot;

    priority = action->priority;
    for (slot = 0; slot < LEN(g_BattleWork.actionQueue); slot++) {
        if (g_BattleWork.actionQueue[slot].priority == PRIORITY_EMPTY) {
            action->orderInPriority = g_BattleWork.nextOrderToAssign[priority];
            g_BattleWork.actionQueue[slot] = *action;
            g_BattleWork.nextOrderToAssign[priority]++;
            g_BattleWork.pendingActionPriority = priority;
            // Defend starts here. Reactions and counters leave the stance alone.
            if (action->priority >= PRIORITY_AI) {
                g_BattleState.combatant[action->unitSlot].stateFlags &= ~UNIT_DEFENDING;
                if ((action->cmdIndex & CMD_INDEX_MASK) == CMD_DEFEND) {
                    g_BattleState.combatant[action->unitSlot].stateFlags |= UNIT_DEFENDING;
                }
            }
            return;
        }
    }
}

// Bypass the pending ring. Dispatch still waits for this priority and order.
void BattleQueueImmediateAction(s32 unitSlot, s32 priority, s32 cmdIndex, s32 attackIndex, s32 targetMask) {
    BattleActionEntry battleAction;

    battleAction.unitSlot = unitSlot;
    battleAction.priority = priority;
    battleAction.cmdIndex = cmdIndex;
    battleAction.attackIndex = attackIndex;
    battleAction.targetMask = targetMask;
    BattleScheduleAction(&battleAction);
}

static s32 BattleAddMessageToStringBuffer(u8* src, u16* args);
static s32 BattleUnitGetPendingConstTicks(s32 unitSlot);
static s32 BattleUnitGetManipulatorSlot(s32 unitSlot);
static void BattleTurnOrderRemove(s32 unitSlot);
static void BattleAddUnitReservedItem(s16 unitSlot, s16 itemId);

// Per-frame battle update, called from BattleUpdateRender
void BattleFrameUpdate(void) {
    const u16 escapePadKeys = PAD_L1 | PAD_R1;
    s32 isEscaping = (g_Pad0Keys & escapePadKeys) == escapePadKeys;
    s32 stopMask = 0;
    s32 errorCode = g_EngineErrorCode;
    s32 i;

    g_BattleFrameCount += 1;

    // Shows the engine error in the battle banner
    if (errorCode >= 0x100) {
        u16 msgArgs[2];
        s32 textId = g_EngineErrorTimer++ / 32 % 3 + BATTLE_TEXT_DATA_ERROR_START;
        s32 strId;

        msgArgs[0] = g_BattleSceneID;
        msgArgs[1] = (u8)errorCode;

        strId = BATTLE_STRING(BattleAddMessageToStringBuffer(SysGetKernBattleTextPtr(textId), msgArgs));
        BattleBannerSetMessage(strId);
        return;
    }

    g_BattleWork.frameRnd = SysRandomTwoBytes();
    BattleProcessEventQueue(EVENT_QUEUE_FRAME);

    // Players whose ATB gauge isn't increasing (stop, sleep, paralyze, etc)
    for (i = 0; i < NUM_PARTY; i++) {
        s32 mask = 1 << i;
        if ((g_BattleState.playerUnitMask & mask) && !g_BattleWork.turn[i].atbIncrement) {
            stopMask |= mask;
        }
    }

    if (!g_BattleState.cycleFlags && isEscaping) {
        if (!(g_BattleData.flags & EVENT_BATTLE_NO_ESCAPE) && (stopMask != g_BattleState.playerUnitMask) &&
            g_BattleData.pincerClearedSide < 2) {
            if ((g_BattleWork.escapeCounter2 != g_BattleWork.escapeCounter1) && !g_BattleWork.escapeCounter1) {
                g_BattleState.cycleFlags |= BATTLE_END_ESCAPED;
                for (i = 0; i < NUM_PARTY; i++) {
                    g_BattleState.combatant[i].idleActionOverride = IDLE_ESCAPING;
                }
            }
            g_BattleWork.escapeCounter2 = g_BattleWork.escapeCounter1;
        } else {
            BattleBannerSetMessage(BATTLE_TEXT_CANNOT_ESCAPE);
        }
    }

    if (g_BattleWork.bannerFramesLeft) {
        BattleBannerSetMessage(g_BattleWork.bannerStringId);
        g_BattleWork.bannerFramesLeft--;
    }

    // Advance the ring even if the schedule has no free slot.
    while (g_BattlePendingActionReadIdx != g_BattlePendingActionWriteIdx) {
        BattleScheduleAction(&g_BattlePendingActions[g_BattlePendingActionReadIdx]);
        g_BattlePendingActionReadIdx++;
        g_BattlePendingActionReadIdx &= LEN(g_BattlePendingActions) - 1;
    }

    // Set the idle action if the player unit is dead, low on HP, suffering a status effect, or attempting to flee
    for (i = 0; i < NUM_PARTY; i++) {
        ActiveCharacterData* charData = &g_ActiveCharacters[i];
        BattleUnit* unit = &g_BattleState.combatant[i];
        u8 idleActionId = unit->idleActionOverride;
        s32 isLowHp = charData->hp * 4;

        // below 25% HP
        isLowHp = isLowHp < charData->maxHp;

        if (g_BattleData.actors[i].displayStatus & STATUS_DEATH) {
            idleActionId = IDLE_DEAD;
        } else if (!g_BattleState.cycleFlags && !idleActionId) {
            const s32 statusMask = STATUS_SLEEP | STATUS_POISON | STATUS_SILENCE | STATUS_D_SENTENCE |
                                   STATUS_PARALYSIS | STATUS_DARKNESS | STATUS_DUAL_DRAIN;

            if (isLowHp || g_BattleData.actors[i].displayStatus & statusMask) {
                idleActionId = IDLE_WEAK;
            }

            if (isEscaping && !((stopMask >> i) & 1)) {
                idleActionId = IDLE_ESCAPING;
            }
        }

        unit->idleActionId = idleActionId;
    }

    // Remaining Death Sentence and Slow-numb counts, 0xFF when the status isn't active
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        BattleTurnWork* turnWork = &g_BattleWork.turn[i];
        s32 constTicks = 0xFF;

        if (g_BattleData.actors[i].displayStatus & STATUS_D_SENTENCE) {
#ifdef KEEP_DEATH_SENTENCE_TIMER_UNSET
            constTicks = turnWork->statusTimers[TIMER_D_SENTENCE];
            if (constTicks != 0xFF) {
                constTicks -= BattleUnitGetPendingConstTicks(i);
            }
#else
            constTicks = turnWork->statusTimers[TIMER_D_SENTENCE] - BattleUnitGetPendingConstTicks(i);
#endif
            if (constTicks < 0) {
                constTicks = 0;
            }
        }
        g_BattleData.actors[i].deathSentenceCount = constTicks;

        constTicks = 0xFF;
        if (g_BattleData.actors[i].displayStatus & STATUS_SLOW_NUMB) {
            constTicks = turnWork->statusTimers[TIMER_SLOW_NUMB] - BattleUnitGetPendingConstTicks(i);
            if (constTicks < 0) {
                constTicks = 0;
            }
        }
        g_BattleData.actors[i].slowNumbCount = constTicks;
    }

    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleData.actors[i].idleActionId = g_BattleState.combatant[i].idleActionId;
    }
}

// Pending actions go into a global queue and are drained once a frame in BattleFrameUpdate
void BattleQueuePendingAction(s16 unitSlot, s16 cmdIndex, s16 attackIndex, u16 targetMask) {
    BattleActionEntry* entry;

    if (g_BattlePendingActionReadIdx == ((g_BattlePendingActionWriteIdx + 1) & (LEN(g_BattlePendingActions) - 1))) {
        return;
    }

    entry = &g_BattlePendingActions[g_BattlePendingActionWriteIdx];
    entry->priority = (cmdIndex == CMD_LIMIT) ? PRIORITY_LIMIT : PRIORITY_COMMAND;
    entry->unitSlot = unitSlot;
    entry->cmdIndex = cmdIndex;
    entry->attackIndex = attackIndex;
    entry->targetMask = targetMask;

    // Item commands reserve what the menu already removed, in case the action is canceled.
    switch (cmdIndex) {
    case CMD_THROW:
    case CMD_ITEM:
    case CMD_W_ITEM:
        BattleAddUnitReservedItem(unitSlot, attackIndex);
        break;
    }

    BattleTurnOrderRemove(BattleUnitGetManipulatorSlot(unitSlot));
    g_BattleWork.activeUnitCmdMask &= ~(1 << unitSlot);
    g_BattleWork.turnReadyUnitMask |= 1 << unitSlot;
    g_BattlePendingActionWriteIdx = (g_BattlePendingActionWriteIdx + 1) & (LEN(g_BattlePendingActions) - 1);
}

void BattleInitTurnWorkHPMP(void) {
    s32 i;

    for (i = 0; i < LEN(g_BattleWork.turn); i++) {
        g_BattleWork.turn[i].prevHP = g_BattleState.combatant[i].curHP;
        g_BattleWork.turn[i].prevMP = g_BattleState.combatant[i].curMP;
    }
}

// The party member who manipulates unitSlot, or unitSlot itself if nobody does
static s32 BattleUnitGetManipulatorSlot(s32 unitSlot) {
    s32 i;

    if (unitSlot >= START_ENEMY && ((g_BattleWork.manipulatedUnitMask >> unitSlot) & 1)) {
        for (i = 0; i < LEN(g_BattleWork.party); i++) {
            if (g_BattleWork.party[i].manipulatedSlot == unitSlot) {
                unitSlot = i;
                break;
            }
        }
    }
    return unitSlot;
}

void BattleUpdateUnitMasks(void) {
    u16 targetableActors = 0;
    s16 coveredEnemies = 0;
    u16 aiControlledActors = 0;
    u16 petrifiedActors = 0;
    u16 downedActors = 0;
    s32 frontCoverFlags;
    s32 enemyFrontRow;
    s32 i;
    s32 j;
    s32 k;
    s32 actorMask;
    u16 enemyMask;
    u32 stateFlags;
    s32 status;
    u16 row;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        actorMask = 1 << i;
        stateFlags = g_BattleState.combatant[i].stateFlags;
        status = g_BattleState.combatant[i].status;

        if (stateFlags & UNIT_TARGETABLE) {
            targetableActors |= actorMask;
        }
        if (stateFlags & UNIT_AI_CONTROLLED) {
            aiControlledActors |= actorMask;
        }
        if (status & STATUS_PETRIFY) {
            petrifiedActors |= actorMask;
        }
        if (status & STATUS_DEATH) {
            downedActors |= actorMask;
        }
        if (status & STATUS_IMPRISONED &&
            (g_BattleWork.imprisonedType == IMPRISONED_STOP || g_BattleWork.imprisonedType == IMPRISONED_STOP_POSE)) {
            downedActors |= actorMask;
        }
    }

    enemyFrontRow = 0xFFFF;
    g_BattleWork.petrifiedMask = petrifiedActors;
    g_BattleData.targetableMask = targetableActors;
    g_BattleData.aiControlledMask = aiControlledActors;
    g_BattleData.downedActors = downedActors;

    for (j = 0; j < NUM_ENEMY; j++) {
        frontCoverFlags = 0;
        enemyMask = 1 << (j + START_ENEMY);
        if (targetableActors & enemyMask) {
            row = g_BattleState.combatant[j + START_ENEMY].formationRow;
            g_BattleState.combatant[j + START_ENEMY].stateFlags &= ~(UNIT_BEHIND_COVER | UNIT_BACK_ROW);
            for (k = 0; k < NUM_ENEMY; k++) {
                if (((targetableActors >> (k + START_ENEMY)) & 1) &&
                    g_BattleState.combatant[k + START_ENEMY].formationRow < row) {
                    frontCoverFlags |= g_BattleData.activeEncounter.formation[k].coverFlags;
                }
            }

            if (g_BattleData.activeEncounter.formation[j].coverFlags & frontCoverFlags) {
                coveredEnemies |= enemyMask;
                g_BattleState.combatant[j + START_ENEMY].stateFlags |= UNIT_BEHIND_COVER;
            }

            if (row < enemyFrontRow) {
                enemyFrontRow = row;
            }
        }
    }

    for (i = 0; i < NUM_ENEMY; i++) {
        if ((targetableActors >> (i + START_ENEMY)) & 1 &&
            g_BattleState.combatant[i + START_ENEMY].formationRow != enemyFrontRow) {
            g_BattleState.combatant[i + START_ENEMY].stateFlags |= UNIT_BACK_ROW;
        }
    }

    g_BattleData.shortRangeTargetMask = targetableActors ^ coveredEnemies;
    g_BattleData.longRangeTargetMask = targetableActors;
    actorMask = g_BattleState.presentMask &
                ((~downedActors & ALLY_TEAM_MASK) | ((aiControlledActors | targetableActors) & ENEMY_TEAM_MASK));
    g_BattleData.unitPresentMask = actorMask;

    if (g_BattleWork.encounterType == SETUP_PINCER) {
        actorMask &= ENEMY_TEAM_MASK;
        // Zones 0 and 2 are the two sides
        for (i = 0; i < 2; i++) {
            if (!(actorMask & g_BattleData.unitZoneMask[i * 2])) {
                break;
            }
        }
        g_BattleData.pincerClearedSide = i;
    }
}

void BattleAnswerDialog(s32 isYes) { g_BattleDialogAnswer = isYes ? DIALOG_YES : DIALOG_NO; }

// Asks whether to go on in the Battle Square. Returns 1 for yes
static s32 BattleAskNextSquareRound(void) {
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
    g_BattleMenuModalWidgetId = WIDGET_HANDICAP;
    BattleMenuWidgetOpen(-1, -1, WIDGET_HANDICAP);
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
s32 BattleAskOtherParty(void) {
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
    g_BattleMenuModalWidgetId = WIDGET_OTHER_PARTY_PROMPT;
    BattleMenuWidgetOpen(-1, -1, WIDGET_OTHER_PARTY_PROMPT);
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

static s32 BattleIsSceneBusy(void) {
    s32 isBusy;

    isBusy = 1;
    if (g_BattlePhase >= BATTLE_PHASE_RUNNING && g_BattlePhase <= BATTLE_PHASE_ENDED &&
        !(g_BattleWaitFlags & BATTLE_WAIT_SCRIPT)) {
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
    while (g_BattleWaitFlags & BATTLE_WAIT_MESSAGE) {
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

// Party commands and the order in which the player gets control of ready units

void BattleInitCharCmdState(s32 unitSlot) {
    g_BattleOriginalAttackCmd[unitSlot] = g_ActiveCharacters[unitSlot].commandMenu[0];
    g_BattleFallbackAttackCmd[unitSlot] = g_BattleOriginalAttackCmd[unitSlot];

    g_BattleFallbackAttackCmd[unitSlot].id = CMD_ATTACK;
    g_BattleFallbackAttackCmd[unitSlot].initialCursorAction =
        g_BattleWork.turn[unitSlot].miscFlags & BATTLE_MISC_LONG_RANGE ? CURSOR_ACTION_TARGET
                                                                       : CURSOR_ACTION_TARGET_IN_REACH;
    g_BattleFallbackAttackCmd[unitSlot].targetFlags = g_BattleWork.setup[unitSlot].targetFlags;
}

s32 BattleGetAttackCommandId(s32 unitSlot) { return g_BattleOriginalAttackCmd[unitSlot].id; }

// The enemy that unitSlot manipulates, or unitSlot itself if there is none
static s32 BattleUnitGetManipulatedSlot(s32 unitSlot) {
    s32 manipulatedSlot;

    if (unitSlot < NUM_PARTY) {
        manipulatedSlot = g_BattleWork.party[unitSlot].manipulatedSlot;
        if ((manipulatedSlot >= START_ENEMY) && ((g_BattleWork.manipulatedUnitMask >> manipulatedSlot) & 1)) {
            unitSlot = manipulatedSlot;
        }
    }
    return unitSlot;
}

static void BattleTurnOrderAdd(s32 unitSlot) {
    u32 i;

    if (g_BattleState.cycleFlags) {
        return;
    }
    for (i = 0; i < LEN(g_BattleTurnOrder); i++) {
        if (g_BattleTurnOrder[i] == unitSlot) {
            return;
        }
        if (g_BattleTurnOrder[i] == 0xFF) {
            g_BattleTurnOrder[i] = unitSlot;
            return;
        }
    }
}

static void BattleTurnOrderRemove(s32 unitSlot) {
    u32 i;

    for (i = 0; i < LEN(g_BattleTurnOrder); i++) {
        if (g_BattleTurnOrder[i] == unitSlot) {
            for (; i < LEN(g_BattleTurnOrder) - 1; i++) {
                g_BattleTurnOrder[i] = g_BattleTurnOrder[i + 1];
                if (g_BattleTurnOrder[i] == 0xFF) {
                    break;
                }
            }
            return;
        }
    }
}

s16 BattleTurnOrderGetFirst(void) {
    s32 first;
    s32 unitSlot;

    unitSlot = -1;
    first = g_BattleTurnOrder[0];
    if (first != 0xFF) {
        first = -1; // never read, but the code differs without it
        unitSlot = BattleUnitGetManipulatedSlot(g_BattleTurnOrder[0]);
    }
    return unitSlot;
}

void BattleTurnOrderPass(void) {
    u8 unitSlot = g_BattleTurnOrder[0];
    if (unitSlot != 0xFF) {
        BattleTurnOrderRemove(unitSlot);
        BattleTurnOrderAdd(unitSlot);
    }
}

void BattleEnableLimitToPlayerWithSpeed(s32 unitSlot) {
    if (g_BattleWork.party[unitSlot].limitLevel != LIMIT_LEVEL_DISABLED) {
        g_BattleData.limitReadyMask |= (1 << unitSlot);
        g_BattleWork.turn[unitSlot].limitSpeedFlag |= 1;
        g_BattleWork.turn[unitSlot].menuListFlags |= MENU_LIST_DIRTY_COMMAND;
    }
}

static void BattleDisableLimitSpeed(s32 unitSlot) {
    g_BattleWork.turn[unitSlot].limitSpeedFlag &= ~1;
    g_BattleWork.turn[unitSlot].menuListFlags |= MENU_LIST_DIRTY_COMMAND;
}

static s32 BattleRefreshMagicMenu(s32 unitSlot, u32 status, s32 first, s32 count);
static void BattleRefreshCmdMenu(s32 unitSlot, u32 status);

static inline void BattleRefreshSpellList(s32 unitSlot, u32 status, u8 flags, s32 disabledBit, s32 first, s32 count) {
    g_BattleWork.turn[unitSlot].menuListFlags = flags & ~disabledBit;
    if (BattleRefreshMagicMenu(unitSlot, status, first, count)) {
        g_BattleWork.turn[unitSlot].menuListFlags |= disabledBit;
    }
}

// The command window asks each submenu for its cached availability.
// Clear this list's dirty bit before refreshing the lists it depends on.
void BattleRefreshMenu(s32 unitSlot, s32 menuType) {
    u8 menuListFlags;
    u32 status;

    if (unitSlot >= NUM_PARTY) {
        return;
    }

    menuListFlags = g_BattleWork.turn[unitSlot].menuListFlags;
    if (!((menuListFlags >> menuType) & 1)) {
        return;
    }

    status = g_BattleData.actors[unitSlot].status;
    menuListFlags &= ~(1 << menuType);
    g_BattleWork.turn[unitSlot].menuListFlags = menuListFlags;

    switch (menuType) {
    case MENU_LIST_COMMAND:
        BattleRefreshCmdMenu(unitSlot, status);
        break;

    case MENU_LIST_MAGIC:
        BattleRefreshSpellList(unitSlot, status, menuListFlags, MENU_LIST_DISABLED_MAGIC, MAGIC_START, NUM_MAGICS);
        break;

    case MENU_LIST_SUMMON:
        BattleRefreshSpellList(unitSlot, status, menuListFlags, MENU_LIST_DISABLED_SUMMON, SUMMON_START, NUM_SUMMONS);
        break;

    case MENU_LIST_ENEMY_SKILL:
        BattleRefreshSpellList(unitSlot, status, menuListFlags, MENU_LIST_DISABLED_ENEMY_SKILL, ENEMY_SKILL_START,
                               NUM_ENEMY_SKILLS);
        break;
    }
}

// Refreshes the menu option flags for a range of magic.
// Returns 1 if none can be cast (menu option is disabled).
static s32 BattleRefreshMagicMenu(s32 unitSlot, u32 status, s32 first, s32 count) {
    // The menu uses the last MP update. BattleCheckActionBlocked charges live MP later.
    s32 displayedMp = g_BattleWork.turn[unitSlot].prevMP;
    MagicRecord* magic = &g_ActiveCharacters[unitSlot].enabledMagic[first];
    s32 noneCastable = 1;
    s32 isNotSilenced = !(status & STATUS_SILENCE);
    s32 isNotFrog = !(status & STATUS_FROG);
    s32 i;

    for (i = 0; i < count; i++) {
        s32 optionFlags = MENU_OPTION_DISABLED;

        if (magic[i].id != MAGIC_NONE) {
            // Spell IDs are relative to the list, even after sorting.
            s32 attackId = magic[i].id + first;
            s32 targetFlags = g_AttackTable[attackId].targetFlags;
            s32 summonDepleted = 0;

            // For magic, allAttacksLeft counts multi-target uses. For summons
            // it counts casts. Enemy skills have neither restriction.
            if (attackId < MAGIC_END) {
                if (targetFlags & TARGET_TOGGLE_MULTIPLE) {
                    if (magic[i].allAttacksLeft == 0 && magic[i].quadraAttacksLeft == 0) {
                        targetFlags &= ~(TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE);
                    }
                    if (targetFlags & TARGET_TOGGLE_MULTIPLE) {
                        optionFlags |= MENU_OPTION_MULTI_TARGET;
                    }
                }
                // Quadra forces multiple targets even without a remaining All use.
                if (magic[i].quadraAttacksLeft) {
                    optionFlags |= MENU_OPTION_MULTI_TARGET;
                    targetFlags &= ~TARGET_TOGGLE_MULTIPLE;
                    targetFlags |= TARGET_MULTIPLE_DEFAULT;
                }
            } else if (attackId < SUMMON_END && magic[i].allAttacksLeft == 0) {
                summonDepleted = 1;
            }

            magic[i].targetFlags = targetFlags;

            // Frogs can still cast Toad
            if (displayedMp >= magic[i].mpCost && !summonDepleted && isNotSilenced &&
                (isNotFrog || attackId == ATTACK_ID_TOAD)) {
                optionFlags &= ~MENU_OPTION_DISABLED;
                noneCastable = 0;
            }
        }

        magic[i].menuOptionFlags = optionFlags;
    }

    return noneCastable;
}

// The first slot alternates between Limit, the equipped attack and the
// fallback attack. Limit-only battles override Frog here.
static void BattleRefreshCmdMenu(s32 unitSlot, u32 status) {
    ActiveCharCommandMenu* cmd = &g_ActiveCharacters[unitSlot].commandMenu[0];
    s32 isFrog;
    s32 i;

    const s32 multipleTargetMask = TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE;

    cmd->menuOptionFlags = MENU_OPTION_NONE;
    isFrog = (status & STATUS_FROG) != 0;

    if ((g_BattleData.limitReadyMask & (1 << unitSlot) && !isFrog) ||
        g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY) {
        cmd->id = CMD_LIMIT;
        cmd->initialCursorAction = g_BattleCommandTable[CMD_LIMIT].initialCursorAction;
        cmd->targetFlags = g_BattleCommandTable[CMD_LIMIT].targetFlags;
        cmd->materiaEffectFlags = 0;
    } else if (cmd->allCount && !isFrog) {
        cmd->id = g_BattleOriginalAttackCmd[unitSlot].id;
        cmd->initialCursorAction = g_BattleOriginalAttackCmd[unitSlot].initialCursorAction;
        cmd->targetFlags = g_BattleOriginalAttackCmd[unitSlot].targetFlags;
        cmd->materiaEffectFlags = g_BattleOriginalAttackCmd[unitSlot].materiaEffectFlags;
    } else {
        cmd->id = g_BattleFallbackAttackCmd[unitSlot].id;
        cmd->initialCursorAction = g_BattleFallbackAttackCmd[unitSlot].initialCursorAction;
        cmd->targetFlags = g_BattleFallbackAttackCmd[unitSlot].targetFlags;
        cmd->materiaEffectFlags = g_BattleFallbackAttackCmd[unitSlot].materiaEffectFlags;
    }

    for (i = 1; i < NUM_BATTLE_COMMANDS; i++) {
        s32 id = cmd[i].id;
        u8 optionFlags;

        if (id == CMD_NONE) {
            continue;
        }

        optionFlags = cmd[i].menuOptionFlags;
        optionFlags &= ~(MENU_OPTION_DISABLED | MENU_OPTION_MULTI_TARGET);

        switch (id) {
        case CMD_MAGIC:
        case CMD_W_MAGIC:
            BattleRefreshMenu(unitSlot, MENU_LIST_MAGIC);
            if (g_BattleWork.turn[unitSlot].menuListFlags & MENU_LIST_DISABLED_MAGIC) {
                optionFlags |= MENU_OPTION_DISABLED;
            }
            break;
        case CMD_SUMMON:
        case CMD_W_SUMMON:
            BattleRefreshMenu(unitSlot, MENU_LIST_SUMMON);
            if (g_BattleWork.turn[unitSlot].menuListFlags & MENU_LIST_DISABLED_SUMMON) {
                optionFlags |= MENU_OPTION_DISABLED;
            }
            break;
        case CMD_ENEMY_SKILL:
            BattleRefreshMenu(unitSlot, MENU_LIST_ENEMY_SKILL);
            if (g_BattleWork.turn[unitSlot].menuListFlags & MENU_LIST_DISABLED_ENEMY_SKILL) {
                optionFlags |= MENU_OPTION_DISABLED;
            }
            break;
        case CMD_ITEM:
        case CMD_W_ITEM:
            if (g_BattleStartFXFlags & START_FX_NO_ITEM_COMMAND) {
                optionFlags |= MENU_OPTION_DISABLED;
            }
            break;

        case CMD_STEAL:
        case CMD_MUG:
            if (cmd[i].allCount == 0) {
                cmd[i].initialCursorAction = CURSOR_ACTION_TARGET_IN_REACH;
            }
            break;
        }

        // As a frog only Attack (the first command), Magic, Item, W-Magic and W-Item are left
        if (isFrog) {
            switch (id) {
            case CMD_MAGIC:
            case CMD_W_MAGIC:
            case CMD_ITEM:
            case CMD_W_ITEM:
                break;
            default:
                optionFlags |= MENU_OPTION_DISABLED;
                break;
            }
        }

        // Without "All" uses left it has a single target
        if ((cmd[i].targetFlags & TARGET_TOGGLE_MULTIPLE) && cmd[i].allCount == 0) {
            cmd[i].targetFlags &= ~multipleTargetMask;
        }

        if ((cmd[i].targetFlags & multipleTargetMask) == multipleTargetMask) {
            optionFlags |= MENU_OPTION_MULTI_TARGET;
        }

        cmd[i].menuOptionFlags = optionFlags;
    }
}

static void BattleEnableEnemySkill(s32 unitSlot, s32 magicId) {
    MagicRecord* magic;

    magic = &g_ActiveCharacters[unitSlot].enabledMagic[magicId];

    magic->menuOptionFlags = MENU_OPTION_DISABLED;
    magic->targetFlags = g_AttackTable[magicId].targetFlags;
    magic->mpCost = g_AttackTable[magicId].mpCost;
    magic->id = magicId - ENEMY_SKILL_START;
}

// Item reservations. A queued command holds its item until it runs or the
// unit gives it up. Released items go back through g_BattleIncomingItemQueue.

void BattleResetReservedItems(void) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        g_BattleReservedItems[i].unitSlot = -1;
        g_BattleReservedItems[i].itemId = ITEM_RESERVATION_EMPTY;
    }
}

// Only consume the first match. W-Item can reserve the same ID twice.
static void BattleRemoveUnitReservedItem(s16 unitSlot, s16 itemId) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        if (g_BattleReservedItems[i].unitSlot == unitSlot && g_BattleReservedItems[i].itemId == itemId) {
            g_BattleReservedItems[i].unitSlot = -1;
            g_BattleReservedItems[i].itemId = ITEM_RESERVATION_EMPTY;
            return;
        }
    }
}

static void BattleAddUnitReservedItem(s16 unitSlot, s16 itemId) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        if (g_BattleReservedItems[i].itemId == ITEM_RESERVATION_EMPTY) {
            g_BattleReservedItems[i].unitSlot = unitSlot;
            g_BattleReservedItems[i].itemId = itemId;
            return;
        }
    }
}

// Move every remaining reservation for this unit to the return queue.
// No full check: 16 writes to an empty ring make it look empty again.
void BattleReleaseUnitReservedItems(s16 unitSlot) {
    s32 i;
    s16 itemId;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        itemId = g_BattleReservedItems[i].itemId;
        if ((itemId != ITEM_RESERVATION_EMPTY) && (g_BattleReservedItems[i].unitSlot == unitSlot)) {
            g_BattleIncomingItemQueue[g_BattleIncomingItemWriteIdx++] = itemId;
            g_BattleIncomingItemWriteIdx &= LEN(g_BattleIncomingItemQueue) - 1;
            g_BattleReservedItems[i].unitSlot = -1;
            g_BattleReservedItems[i].itemId = ITEM_RESERVATION_EMPTY;
        }
    }
}

// Adds the items in g_BattleIncomingItemQueue to the battle item list: one more of an
// item already listed (up to 99), otherwise a new entry in the first empty slot. Materia are left out
void BattleProcessIncomingItems(void) {
    BattleItemEntry* inventory;
    BattleItemEntry* newStack;
    s16 itemId;
    s32 firstEmptySlot;
    s32 requiredRows;
    s32 i;

    while (g_BattleIncomingItemWriteIdx != g_BattleIncomingItemReadIdx) {
        inventory = g_BattleItemList;
        firstEmptySlot = -1;
        itemId = g_BattleIncomingItemQueue[g_BattleIncomingItemReadIdx++];

        if (itemId < MATERIA_ID_START) {
            requiredRows = 0;

            // A matching stack wins over an earlier hole, even at 99.
            for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
                if (inventory[i].id == itemId) {
                    if (inventory[i].count < MAX_INVENTORY_STACK) {
                        inventory[i].count++;
                    }
                    break;
                }

                if (inventory[i].id == ITEM_NONE && firstEmptySlot == -1) {
                    firstEmptySlot = i;
                }
            }

            if (i == MAX_INVENTORY_COUNT && firstEmptySlot != -1) {
                newStack = &g_BattleItemList[firstEmptySlot];
                newStack->count = 1;
                newStack->targetFlags = TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW;
                newStack->id = itemId;

                if (itemId < INV_TYPE_ITEM_END) {
                    newStack->targetFlags = g_ItemTable[itemId].targetFlags;
                    newStack->restrictionMask = g_ItemTable[itemId].restrictionMask;
                } else if (itemId < INV_TYPE_WEAPON_END) {
                    newStack->targetFlags = g_WeaponTable[itemId - INV_TYPE_WEAPON_START].targetFlags;
                    newStack->restrictionMask = g_WeaponTable[itemId - INV_TYPE_WEAPON_START].restrictionMask;
                } else if (itemId < INV_TYPE_ARMOR_END) {
                    newStack->restrictionMask = g_ArmorTable[itemId - INV_TYPE_ARMOR_START].restrictionMask;
                } else if (itemId < INV_TYPE_ACCESSORY_END) {
                    newStack->restrictionMask = g_AccessoryTable[itemId - INV_TYPE_ACCESSORY_START].restrictionMask;
                }

                newStack->restrictionMask &= BATTLE_ITEM_RESTRICT_MASK;
                // Bug: one row too few for an even slot (a row has two items), the list can't be scrolled to it
                requiredRows = (firstEmptySlot + 1) / 2;
            }

            g_BattleItemListDirty = -1;
            if (g_BattleItemMenuRowCount < requiredRows) {
                g_BattleItemMenuRowCount = requiredRows;
            }
        }

        g_BattleIncomingItemReadIdx &= LEN(g_BattleIncomingItemQueue) - 1;
    }
}

// Returns ITEM_NONE when nothing can be thrown or the picked item isn't a weapon
static s32 BattlePickRandomThrowItem(void) {
    u16 candidates[MAX_INVENTORY_COUNT];
    s32 count;
    s32 i;
    s32 itemId;
    s32 pick;
    s32 slotId;
    s32 flags;

    itemId = ITEM_NONE;
    count = 0;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        slotId = g_BattleItemList[i].id;
        flags = g_BattleItemList[i].restrictionMask;
        if (slotId != ITEM_NONE && !(flags & (ITEM_RESTRICT_SELL | ITEM_RESTRICT_THROW))) {
            candidates[count] = slotId;
            count++;
        }
    }
    // Validate the weapon range after the roll, without retrying a bad pick.
    if (count != 0) {
        pick = candidates[SysGetRandomByteRange(count)];
        if (pick >= INV_TYPE_WEAPON_START && pick < INV_TYPE_WEAPON_END) {
            BattleQueueEvent(EVENT_QUEUE_VSYNC, 0, VSYNC_EVENT_REMOVE_ITEM, pick);
            itemId = pick;
        }
    }
    return itemId;
}

static s32 BattleGetRndMasterCommand(s32 _) {
    static const u8 masterCommands[] = {CMD_STEAL,     CMD_SENSE,      CMD_THROW, CMD_MORPH,
                                        CMD_DEATHBLOW, CMD_MANIPULATE, CMD_MIME};
    return masterCommands[SysGetRandomByteRange(LEN(masterCommands))];
}

static s32 BattleGetRndMasterMagic(s32 _) {
    return SysGetRandomByteRange(NUM_MAGICS - 2); // Ignore last two magic entries, they are empty
}

static s32 BattleGetRndMasterSummon(s32 _) { return SysGetRandomByteRange(NUM_SUMMONS) + SUMMON_START; }

// COUNTER_ANY_COMMAND, COUNTER_ANY_MAGIC and COUNTER_ANY_SUMMON
s32 (*const g_BattleRndMasterJmpTbl[3])(s32) = {
    BattleGetRndMasterCommand,
    BattleGetRndMasterMagic,
    BattleGetRndMasterSummon,
};

// CounterActionKind order. CMD_NONE takes the command from the linked materia.
const u8 g_BattleAutoActionKindTable[NUM_COUNTER_KINDS] = {CMD_MAGIC, CMD_NONE, CMD_ATTACK};

// Read the target flags before converting a summon to its command-relative index.
u8 BattleGetRndAutoBattleAction(s32 unitSlot, s32 kind, s32 actionId, BattleAutoAction* autoAction) {
    u8 targetFlags;

    autoAction->cmdIndex = g_BattleAutoActionKindTable[kind];
    autoAction->attackIndex = -1;

    targetFlags = (TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW);
    if (autoAction->cmdIndex != CMD_ATTACK) {
        autoAction->attackIndex = actionId;

        // Master materia: a random command, spell or summon
        if (actionId >= COUNTER_ANY_COMMAND) {
            autoAction->attackIndex = g_BattleRndMasterJmpTbl[actionId - COUNTER_ANY_COMMAND](unitSlot);
        }

        if (autoAction->cmdIndex == CMD_MAGIC) {
            targetFlags = g_AttackTable[autoAction->attackIndex].targetFlags;
            if (autoAction->attackIndex >= SUMMON_START) {
                autoAction->cmdIndex = CMD_SUMMON;
                autoAction->attackIndex -= SUMMON_START;
            }
        } else {
            autoAction->cmdIndex = autoAction->attackIndex;
            autoAction->attackIndex = -1;
            targetFlags = g_BattleCommandTable[autoAction->cmdIndex].targetFlags;
        }
    }
    return targetFlags;
}

// Each matching materia rolls independently in the order MAIN equipped it.
void BattleAddAutoBattleActionByChance(s32 unitSlot, s32 trigger) {
    BattleAutoAction autoAction;
    s32 chancePercent;
    s32 targetMask;
    s32 priority;
    s32 i;
    s32 kind; // CounterActionKind

    const s32 inactionStatuses = STATUS_SLEEP | STATUS_CONFUSE | STATUS_STOP | STATUS_FROG | STATUS_PETRIFY |
                                 STATUS_BERSERK | STATUS_PARALYSIS | STATUS_IMPRISONED;

    if (trigger != COUNTER_TRIGGER_FINAL_ATTACK && (g_BattleState.combatant[unitSlot].status & inactionStatuses)) {
        return;
    }
    if (unitSlot >= NUM_PARTY) {
        return;
    }
    if (g_BattleState.combatant[unitSlot].stateFlags & UNIT_AI_CONTROLLED) {
        return;
    }

    // The original tests UNIT_AI_CONTROLLED a second time.
    if (!(g_BattleState.combatant[unitSlot].stateFlags & UNIT_AI_CONTROLLED)) {
        ActiveCharEnabledCounter* counters = g_ActiveCharacters[unitSlot].enabledCounters;
        for (i = 0; i < LEN(g_ActiveCharacters[unitSlot].enabledCounters); i++) {
            s32 counterGroupStart = COUNTER_TYPE_BASE(trigger);
            for (kind = 0; kind < LEN(g_BattleAutoActionKindTable); kind++) {
                if (counters[i].counterType != counterGroupStart + kind) {
                    continue;
                }

                chancePercent = counters[i].chanceOrUses;
                if (!chancePercent) {
                    continue;
                }

                // A Final Attack charge is spent before queuing. Even a guaranteed
                // action advances the RNG before a possible Master materia roll.
                if (trigger == COUNTER_TRIGGER_FINAL_ATTACK) {
                    chancePercent = 100;
                    counters[i].chanceOrUses--;
                }

                if (SysGetRandomByteRange(100) >= chancePercent) {
                    continue;
                }

                if (BattleGetRndAutoBattleAction(unitSlot, kind, counters[i].actionId, &autoAction) &
                    TARGET_START_ENEMY_ROW) {
                    targetMask = g_BattleState.combatant[unitSlot].attackerMask;
                } else {
                    targetMask = 1 << unitSlot;
                }

                switch (trigger) {
                case COUNTER_TRIGGER_FINAL_ATTACK:
                    priority = PRIORITY_REACTION;
                    targetMask &= ALLY_TEAM_MASK; // Party side only
                    break;
                case COUNTER_TRIGGER_SNEAK_ATTACK:
                    priority = PRIORITY_COUNTER;
                    g_BattleWork.turn[unitSlot].miscFlags |= BATTLE_MISC_SNEAK_ATTACK;
                    targetMask = 0;
                    break;
                case COUNTER_TRIGGER_HIT:
                    priority = PRIORITY_COUNTER;
                    break;
                }

                BattleQueueImmediateAction(unitSlot, priority, autoAction.cmdIndex, autoAction.attackIndex, targetMask);
            }
        }
    }
}

// Battle messages and AI script selection

#ifdef SEPARATE_BATTLE_MESSAGE_COPY
s32 BattleCopyMessageWithArgs(u8* dst, const u8* src, const u16* args) {
    s32 len = 0;
    u8 value;

    while (1) {
        value = *src++;
        len++;
        *dst++ = value;
        if (value == TEXT_END) {
            break;
        }
        if (value == TEXT_BACK_REF) {
            *dst++ = *src++;
            len++;
        } else if (value >= BATTLE_MSG_ARG_START && value <= BATTLE_MSG_ARG_END) {
            u8 curr = *src++;
            u8 next = *src++;

            if (curr == 0xFF && next == 0xFF) {
                u16 arg = *args++;
                curr = arg >> 8;
                next = arg;
            }
            *dst++ = curr;
            *dst++ = next;
            len += 2;
        }
    }
    return len;
}
#endif

// Copies a message with its arguments into the string buffer. Returns its slot, see BATTLE_STRING
static s32 BattleAddMessageToStringBuffer(u8* src, u16* args) {
    u8 buf[0x100];
    s32 len;
    s32 slot;
    s32 i;
#ifndef SEPARATE_BATTLE_MESSAGE_COPY
    u8 value;
#endif

#ifdef SEPARATE_BATTLE_MESSAGE_COPY
    len = BattleCopyMessageWithArgs(buf, src, args);
#else
    len = 0;
    while (1) {
        value = *src++;
        buf[len++] = value;
        if (value == TEXT_END) {
            break;
        }
        if (value == TEXT_BACK_REF) {
            buf[len++] = *src++;
        } else if (value >= BATTLE_MSG_ARG_START && value <= BATTLE_MSG_ARG_END) {
            u8 curr = *src++;
            u8 next = *src++;

            if (curr == 0xFF && next == 0xFF) {
                u16 arg = *args++;
                curr = arg >> 8;
                next = arg;
            }
            buf[len++] = curr;
            buf[len++] = next;
        }
    }
#endif
    if (g_BattleStringBufferPos + len > LEN(g_BattleStringBuffer)) {
        g_BattleStringBufferPos = 0;
    }
    slot = g_BattleStringSlot++;
    g_BattleStringOffsets[slot] = g_BattleStringBufferPos;
    g_BattleStringSlot &= LEN(g_BattleStringOffsets) - 1;
    for (i = 0; i < len; i++) {
        g_BattleStringBuffer[g_BattleStringBufferPos + i] = buf[i];
    }
    g_BattleStringBufferPos += len;
    return slot;
}

s8* BattleGetStringPtrFromStringBuffer(s32 slot) { return &g_BattleStringBuffer[g_BattleStringOffsets[slot]]; }

// The offset argument starts as a table index. A missing unit passes -1.
// Both offsets are in bytes. The first selects a unit's or formation's
// table, the second is relative to that table. Either can be absent (0xFFFF).
static u8* BattleGetAiScript(u16* table, s32 offset, s32 scriptType) {
    u8* script = NULL;
    u16* scriptTable;

    if (offset != -1) {
        offset = table[offset];
        if (offset != 0xFFFF) {
            scriptTable = table + (offset >> 1);
            offset = scriptTable[scriptType];
            if (offset != 0xFFFF) {
                script = (u8*)scriptTable + offset;
            }
        }
    }
    return script;
}

// Runs one of a unit's AI scripts (BattleAiScriptType); its actions are queued at `priority`
void BattleRunUnitScript(s32 unitSlot, s32 scriptType, s32 priority) {
    u8* script = NULL;
    s32 presetIdx = -1;
    s32 remapped;
    s32 i;
    struct {
        u8 modelScale;
        u8 idleActionId; // saved, but not compared below
        u8 hurtActionId;
        u8 unused[2];
    } snapshot[NUM_BATTLE_ACTOR];

    g_BattleWork.activeScriptMask |= 1 << scriptType;

    if (unitSlot >= START_ENEMY) {
        s32 enemyIndex = unitSlot - START_ENEMY;
        s32 enemyTypeIndex = g_BattleData.activeEncounter.formation[enemyIndex].enemyTypeIndex;
        script = BattleGetAiScript((u16*)g_BattleWork.aiScriptBuffer, enemyTypeIndex, scriptType);
    } else if (unitSlot < NUM_PARTY) {
        presetIdx = g_BattleData.actors[unitSlot].charId;
        if (presetIdx != -1) {
            remapped = g_BattlePartyScriptOverride[presetIdx];
            if (remapped != 0xFF) {
                presetIdx = remapped;
            }
        }
        script = BattleGetAiScript(g_PartyAIScripts, presetIdx, scriptType);
    }

    if (script) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            snapshot[i].modelScale = g_BattleState.combatant[i].modelScale;
            snapshot[i].idleActionId = g_BattleState.combatant[i].idleActionId;
            snapshot[i].hurtActionId = g_BattleState.combatant[i].hurtActionId;
        }
        BattleInitScriptContext(unitSlot, priority);
        BattleOpcodeCycle(unitSlot, script, presetIdx);
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (snapshot[i].modelScale != g_BattleState.combatant[i].modelScale) {
                BattleActionQueueAdd(i, QUEUE_ENTRY_SCALE, g_BattleState.combatant[i].modelScale, 16);
            }
            if (snapshot[i].hurtActionId != g_BattleState.combatant[i].hurtActionId) {
                BattleReplaceTargetHurtAnim(i, snapshot[i].hurtActionId, g_BattleState.combatant[i].hurtActionId, 0);
            }
        }
    }
}

void BattleExecFormationAIScripts(void) {
    u8* script;
    s32 i;

    BattleInitScriptContext(-1, PRIORITY_REACTION);
    for (i = 0; i < NUM_AI_SCRIPTS; i++) {
        if ((g_BattleWork.activeScriptMask >> i) & 1) {
            g_BattleWork.activeScriptMask &= ~(1 << i);
            script = BattleGetAiScript(g_BattleWork.formationAI.scriptOffsets, g_BattleState.sceneID & 3, i);
            if (script != NULL) {
                BattleOpcodeCycle(FORMATION_SCRIPT_SLOT, script, -1);
            }
        }
    }
}

// Counts the kill and runs the victim's KO script and Final Attack
// byTimer: the unit lost its last HP to Dual Drain or IMPRISONED_DRAIN, not to an action
void BattleProcessUnitKilled(s32 attackerSlot, s32 victimSlot, s32 byTimer) {
    s32 clearKillMark;
    u8 nextAssignedOrder;

    clearKillMark = 0;
    if (victimSlot >= START_ENEMY) {
        // Count an enemy only once
        if (!(g_BattleWork.turn[victimSlot].miscFlags & BATTLE_MISC_KILL_COUNTED)) {
            g_BattleWork.turn[victimSlot].miscFlags |= BATTLE_MISC_KILL_COUNTED;
            if (attackerSlot < NUM_PARTY) {
                g_BattleWork.party[attackerSlot].killCount++;
            }
        }
    }

    if (!(g_BattleState.combatant[victimSlot].stateFlags & UNIT_KO_PROCESSED)) {
        nextAssignedOrder = g_BattleWork.nextOrderToAssign[PRIORITY_REACTION];
        g_BattleState.combatant[victimSlot].stateFlags |= UNIT_KO_PROCESSED;

        if (attackerSlot >= START_ENEMY) {
            BattleAddAutoBattleActionByChance(victimSlot, COUNTER_TRIGGER_FINAL_ATTACK);
        }

        if (attackerSlot != victimSlot) {
            g_BattleState.combatant[victimSlot].attackerMask = 1 << attackerSlot;
        } else {
            g_BattleState.combatant[victimSlot].attackerMask = 0;
        }

        BattleRunUnitScript(victimSlot, AI_SCRIPT_KO, PRIORITY_REACTION);

        // The default KO action follows only if Final Attack or the KO script queued something, or no action killed
        // the unit
        if ((g_BattleWork.nextOrderToAssign[PRIORITY_REACTION] != nextAssignedOrder) || (byTimer != 0)) {
            if (!(g_BattleState.combatant[victimSlot].stateFlags & UNIT_DEATH_IMMUNE)) {
                g_BattleState.scriptTargetMask = 1 << victimSlot;
                // The original has no declaration here either: the slot is passed without a conversion to s16
                BattleQueueOpcodeAction(victimSlot, CMD_KO, 0);
            }
            clearKillMark = 1;
        }
    }
    if (g_BattleState.combatant[victimSlot].stateFlags & UNIT_DEATH_IMMUNE) {
        clearKillMark = 1;
    }

    if (clearKillMark != 0 && byTimer == 0) {
        BattleClearTargetKillFlags(victimSlot);
    }
}

static void BattleSetPartyScriptOverride(s32 charId, s32 scriptIndex) {
    g_BattlePartyScriptOverride[charId] = scriptIndex;
}

static u16 BattleTakeItemFromSlot(s32 itemIndex) {
    u16 itemId = ITEM_NONE;

    if (g_BattleItemList[itemIndex].count != 0) {
        g_BattleItemList[itemIndex].count--;
        itemId = g_BattleItemList[itemIndex].id;
        if (g_BattleItemList[itemIndex].count == 0) {
            g_BattleItemList[itemIndex].id = ITEM_NONE;
            g_BattleItemList[itemIndex].restrictionMask = ITEM_RESTRICT_BATTLE | ITEM_RESTRICT_THROW;
        }
        g_BattleItemListDirty = -1;
    }
    return itemId;
}

// Event callbacks for VSync, rendering and the main battle loop

// Empties the ATB gauge and clears the turn-ready bit of the unit in control of unitSlot:
// its manipulator if it is a manipulated enemy, otherwise unitSlot itself.
void BattleUnitResetAtbGauge(s32 unitSlot, s32 param) {
    unitSlot = BattleUnitGetManipulatorSlot(unitSlot);
    g_BattleWork.turn[unitSlot].atbGauge = 0;
    g_BattleWork.turnReadyUnitMask &= ~(1 << unitSlot);
}

void BattleUnitCloseCommandMenu(s32 unitSlot, s32 param) { BattleTurnOrderRemove(unitSlot); }

void BattleUnitResetLimit(s32 unitSlot, s32 param) {
    if (unitSlot < NUM_PARTY) {
        BattleDisableLimitSpeed(unitSlot);
        g_ActiveCharacters[unitSlot].limitGauge = 0;
        g_BattleData.limitReadyMask &= ~(1 << unitSlot);
    }
}

void BattleUnitChkClearActiveTurn(s32 unitSlot, s32 param) {
    BattleTurnOrderRemove(unitSlot);
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        if (g_BattleWork.turn[unitSlot].atbGauge == ATB_FULL) {
            BattleTurnOrderAdd(unitSlot);
            return;
        }
        g_BattleWork.activeUnitCmdMask &= ~(1 << unitSlot);
    }
}

void BattleUnitResetAtbLimitTurn(s32 unitSlot, s32 param) {
    BattleUnitResetAtbGauge(unitSlot, param);
    BattleUnitResetLimit(unitSlot, param);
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

void BattleUnitSetDisabledTurn(s32 unitSlot, s32 param) {
    BattleTurnOrderRemove(unitSlot);
    g_BattleWork.disabledUnitMask |= 1 << unitSlot;
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        BattleQueuePendingAction(unitSlot, BattleGetAttackCommandId(unitSlot), 0, 0);
    }
}

void BattleUnitClrDisabledTurn(s32 unitSlot, s32 param) { g_BattleWork.disabledUnitMask &= ~(1 << unitSlot); }

void BattleUnitSetManipulated(s32 unitSlot, s32 isManipulated) {
    if (isManipulated) {
        BattleUnitResetAtbLimitTurn(unitSlot, isManipulated);
        g_BattleWork.manipulatedUnitMask |= 1 << unitSlot;
        return;
    }

    g_BattleWork.manipulatedUnitMask &= ~(1 << unitSlot);
    if ((g_BattleWork.activeUnitCmdMask >> unitSlot) & 1) {
        BattleTurnOrderRemove(unitSlot);
        BattleQueuePendingAction(unitSlot, CMD_DEFERRED, 0, 0);
    }
}

// Enemies pick among sellable slots. A stack of 99 has the same weight as a single item.
void BattleUnitStealRndPartyItem(s32 unitSlot, s32 param) {
    s32 eligibleSlots = 0;
    u16 itemId = ITEM_NONE;
    s32 selection;
    s32 i;

    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        if (g_BattleItemList[i].id != ITEM_NONE && !(g_BattleItemList[i].restrictionMask & ITEM_RESTRICT_SELL)) {
            eligibleSlots++;
        }
    }

    if (eligibleSlots == 0) {
        return;
    }

    // The frame roll picks a zero-based position among those slots.
    selection = g_BattleWork.frameRnd % eligibleSlots;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        if (g_BattleItemList[i].id != ITEM_NONE && !(g_BattleItemList[i].restrictionMask & ITEM_RESTRICT_SELL) &&
            --selection < 0) {
            itemId = BattleTakeItemFromSlot(i);
            break;
        }
    }

    if (itemId != ITEM_NONE) {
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

    for (i = 0; i < NUM_PARTY; i++) {
        if (!((g_BattleWork.disabledUnitMask >> i) & 1)) {
            if ((g_BattleWork.turnReadyUnitMask >> i) & 1) {
                g_BattleWork.turnReadyUnitMask &= ~(1 << i);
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
                BattleTakeItemFromSlot(i);
            }
            return;
        }
    }
}

void BattleFrameEventNop(void) {}

void BattleSetLimitBreakStringToDisplay(s32 unitSlot, s32 param) {
    u16 msgArgs = g_BattleData.actors[unitSlot].charId;
    u8* text = SysGetKernBattleTextPtr(BATTLE_TEXT_LIMIT_BREAK);

    g_BattleWork.bannerStringId = BATTLE_STRING(BattleAddMessageToStringBuffer(text, &msgArgs));
    g_BattleWork.bannerFramesLeft = 15;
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
        g_BattleState.combatant[i].unitLetterIndex = -1;
        g_BattleState.combatant[i].status = 0;
        g_BattleState.combatant[i].stateFlags = 0;
        g_BattleWork.turn[i].hpChangeRate = 0;

        for (j = 0; j < NUM_STATUS_TIMERS; j++) {
            g_BattleWork.turn[i].statusTimers[j] = 0;
        }

        for (j = 0; j < LEN(g_BattleWork.actionQueue); j++) {
            if (g_BattleWork.actionQueue[j].unitSlot == i) {
                g_BattleWork.actionQueue[j].unitSlot = ACTION_CANCELED_SLOT;
            }
        }

        BattleUnitCalcSpeed(i);
        BattleReleaseUnitReservedItems(i);
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_RESET_TURN, 0);
    }
}

void BattleSetItemWasStolenStringToDisplay(s32 unitSlot, s32 itemId) {
    u16 msgArgs = itemId;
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
            g_ActiveCharacters[unitSlot].maxHp = g_BattleState.combatant[unitSlot].maxHP;
            g_ActiveCharacters[unitSlot].maxMp = g_BattleState.combatant[unitSlot].maxMP;
        } else {
            g_ActiveCharacters[unitSlot].maxHp = g_BattleWork.party[unitSlot].maxHP;
            g_ActiveCharacters[unitSlot].maxMp = g_BattleWork.party[unitSlot].maxMP;
        }
    }
}

void BattleMainEventLastNop(void) {}

s32 BattleGetNextEventQueueIndex(s32 index) { return (index + 1) & (BATTLE_EVENT_QUEUE_SIZE - 1); }

void BattleEventQueueInit(void) {
    s32 i;
    s32 j;

    for (i = 0; i < NUM_EVENT_QUEUES; i++) {
        for (j = BATTLE_EVENT_QUEUE_SIZE - 1; j >= 0; j--) {
            g_BattleCallbackEvent[i][j].unitSlot = CALLBACK_SLOT_EMPTY;
        }
        g_BattleEventQueueReadIdx[i] = 0;
        g_BattleEventQueueWriteIdx[i] = 0;
    }
}

void BattleQueueEvent(s32 queue, s32 unitSlot, s32 callbackId, s32 param) {
    s32 index = g_BattleEventQueueWriteIdx[queue];
    BattleCallbackEvent* event = &g_BattleCallbackEvent[queue][index];

    if (event->unitSlot != CALLBACK_SLOT_EMPTY) {
        return;
    }
    event->param = param;
    event->callbackId = callbackId;
    event->unitSlot = unitSlot;
    g_BattleEventQueueWriteIdx[queue] = BattleGetNextEventQueueIndex(index);
}

void BattleProcessEventQueue(s32 queue) {
    BattleCallbackEvent* event;
    s32 i;

    while ((event = &g_BattleCallbackEvent[queue][i = g_BattleEventQueueReadIdx[queue]])->unitSlot !=
           CALLBACK_SLOT_EMPTY) {
        g_BattleEventHandlerTables[queue][event->callbackId](event->unitSlot, event->param);
        event->unitSlot = CALLBACK_SLOT_EMPTY;
        g_BattleEventQueueReadIdx[queue] = BattleGetNextEventQueueIndex(i);
    }
}

// Command script handlers. Each command resolves its attack data, targeting
// and additional effect before passing the action to BattleActionExecute.

void BattleResolveMagicActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = MAGIC_START + g_CurrentAction->relativeActionIndex;
}

void BattleResolveSummonActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = SUMMON_START + g_CurrentAction->relativeActionIndex;
}

void BattleActionUseItem(void) {
    g_CurrentAction->absoluteActionIndex = g_CurrentAction->relativeActionIndex;
    g_CurrentAction->attackEffectId = g_CurrentAction->relativeActionIndex;
    BattleRemoveUnitReservedItem(g_CurrentAction->actorSlot, g_CurrentAction->absoluteActionIndex);
    if (!(g_CurrentAction->allowedTargetsMask & ALLY_TEAM_MASK)) {
        g_CurrentAction->animId = ANIM_USE_ITEM_ON_ENEMY;
    } else {
        g_CurrentAction->animId = ANIM_USE_ITEM;
    }
}

void BattleSetupThrowAction(void) {
    s32 id;
    s32 weapon;

    if (g_CurrentAction->relativeActionIndex == ITEM_NONE) {
        g_CurrentAction->relativeActionIndex = BattlePickRandomThrowItem() & 0xFFFF;
    }
    id = g_CurrentAction->relativeActionIndex;
    if (id != ITEM_NONE) {
        g_CurrentAction->absoluteActionIndex = id;
        g_CurrentAction->displayActionIndex = g_CurrentAction->relativeActionIndex;
        g_CurrentAction->attackEffectId = g_CurrentAction->relativeActionIndex - INV_TYPE_WEAPON_START;
        BattleRemoveUnitReservedItem(g_CurrentAction->actorSlot, g_CurrentAction->absoluteActionIndex);
        g_CurrentAction->power = NORMAL_WEAPON_POWER;
        weapon = g_CurrentAction->attackEffectId;
        g_CurrentAction->throwAttackPower =
            g_WeaponTable[weapon].attack + g_ActiveCharacters[g_CurrentAction->actorSlot].strength;
        g_CurrentAction->impactEffectId = g_WeaponTable[weapon].impactEffect;
    } else {
        g_CurrentAction->animId = -1;
    }
}

void BattleSetupCoinThrowAction(void) {
    s32 cost = g_CurrentAction->relativeActionIndex * 10;
    s32 i;

    // -1 from an auto battle materia, no fixed amount: enough to kill the strongest enemy when split between all of
    // them
    if (g_CurrentAction->relativeActionIndex == 0xFFFF) {
        s32 highestHp = 0;
        s32 numEnemies = 0;

        for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
            if (((g_BattleData.targetableMask & ENEMY_TEAM_MASK) >> i) & 1) {
                if (highestHp < g_BattleState.combatant[i].curHP) {
                    highestHp = g_BattleState.combatant[i].curHP;
                }
                numEnemies++;
            }
        }

        if (highestHp > 10000) {
            highestHp = 10000;
        }

        cost = highestHp * numEnemies * 10;
    }

    if (cost > COIN_MAX) {
        cost = COIN_MAX;
    }

    if (!(g_CurrentAction->actionFlags & ACTION_MIMED)) {
        if (Savemap.gil < cost) {
            cost = Savemap.gil;
        }
        Savemap.gil -= cost;
    }

    g_CurrentAction->relativeActionIndex = cost / 10;
    g_CurrentAction->power = cost / 10;
    g_CurrentAction->displayActionIndex = g_CurrentAction->relativeActionIndex;
}

void BattleResolveEnemySkillActionIndex(void) {
    g_CurrentAction->absoluteActionIndex = ENEMY_SKILL_START + g_CurrentAction->relativeActionIndex;
}

static u32 BattleCanChangeRow(void);

void BattleActionChangeRow(void) {
    s32 animId;

    g_CurrentAction->animId = -1;
    if (BattleCanChangeRow() != 0) {
        animId = ANIM_STEP_BACK;
        if (g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags & UNIT_BACK_ROW) {
            animId = ANIM_STEP_FORWARD;
        }
        g_CurrentAction->animId = animId;
        g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags ^= UNIT_BACK_ROW;
    }
}

void BattleActionDefend(void) {}

// Limit Breaks from 0x60 are attacks of the kernel's table (Tifa's, Cait Sith's, those of Vincent's forms); the
// others come 7 per character in the order Cloud, Barret, Aerith, Tifa, Cid, Red XIII, Cait Sith and Vincent, Yuffie
void BattleResolveLimitActionIndex(void) {
    s32 unitSlot;
    s32 relativeActionIndex;

    unitSlot = g_CurrentAction->actorSlot;
    if (unitSlot >= START_ENEMY) {
        SysSetEngineErrorCode(BATTLE_ERROR_ENEMY_LIMIT, unitSlot);
        return;
    }
    relativeActionIndex = g_CurrentAction->relativeActionIndex;
    g_CurrentAction->absoluteActionIndex = relativeActionIndex;
    if (relativeActionIndex < ATTACK_ID_FAT_CHOCOBO) {
        g_CurrentAction->absoluteActionIndex = relativeActionIndex + LIMIT_START;
        g_BattleWork.party[unitSlot].limitBar = 0;
        g_BattleWork.party[unitSlot].limitCount++;
        if (!(g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY)) {
            BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_RESET_LIMIT, 0);
        }
    }
}

// When an enemy attacks, rewrites the cmd index as the appropriate type
// based on the absolute index, and stores the relative index as the one to display
void BattleActionResolveEnemyAttack(void) {
    g_CurrentAction->absoluteActionIndex = g_BattleWork.attackIDs[g_CurrentAction->relativeActionIndex];
    if (g_CurrentAction->queuedCmdIndex == CMD_ENEMY_ATTACK) {
        u16 bases[] = {MAGIC_START, SUMMON_START, ENEMY_SKILL_START, ENEMY_SKILL_END, SCENE_ATTACK_START};
        u8 cmds[] = {CMD_MAGIC, CMD_SUMMON, CMD_ENEMY_SKILL, CMD_LIMIT};
        u32 i;

        for (i = 0; i < LEN(bases) - 1; i++) {
            if (g_CurrentAction->absoluteActionIndex < bases[i + 1]) {
                g_CurrentAction->cmdIndex = cmds[i];
                g_CurrentAction->displayActionIndex = g_CurrentAction->absoluteActionIndex - bases[i];
                break;
            }
        }
    }
}

// Animations of the attacks from ENEMY_SKILL_END on, 0xFF = the one of the command
const u8 g_BattleKernelAttackAnims[32] = {
    0xFF, 0xFF, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41,
    0x42, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
    0x43, 0x48, 0x44, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

void BattleActionManipulate(void) {
    g_CurrentAction->statusChanges[STATUS_INFLICT] = STATUS_MANIPULATE;
    g_CurrentAction->endTextId = BATTLE_TEXT_CANNOT_MANIPULATE;
}

void BattleActionShowMessage(void) { BattleQueueMessage(g_CurrentAction->relativeActionIndex); }

void BattleActionSelectTargets(void) { BattleSelectTargets(); }

void BattleActionTargetSelf(void) {
    g_CurrentAction->targetFlags = 0;
    g_CurrentAction->allowedTargetsMask = 1 << g_CurrentAction->actorSlot;
}

static void BattleSetDefaultTargetFlags(s32 targetFlags);
static void BattleSetActionEffect(s32 effectId, s32 effectModifier);
static void BattleSetActionStatusChange(u32 change, s32 statusMask);

// Caller handles an empty counter differently for summons and All.
static inline void BattleSpendSpellUse(MagicRecord* spell, s32 dirtyList) {
    if (spell->allAttacksLeft != SPELL_COUNT_INFINITE) {
        spell->allAttacksLeft--;
        BattleQueueEvent(EVENT_QUEUE_MAIN, g_CurrentAction->actorSlot, MAIN_EVENT_MENU_LIST_FLAGS, dirtyList);
    }
}

// Loads the AttackData for a Magic/Summon/E.Skill/Limit/enemy attack action into g_CurrentAction
void BattleActionLoadAttack(void) {
    s32 cameraId = 0xFFFF;
    AttackData* attackData = NULL;
    s32 isDeathSentenceExpiry = 0;
    s32 i;
    s32 j;

    g_CurrentAction->mpCost = -1;
    if (g_CurrentAction->cmdIndex == CMD_ENEMY_ATTACK) {
        s32 index = BattleGetSceneAttackIndex(g_CurrentAction->absoluteActionIndex);
        attackData = &g_BattleWork.attacks[index];
        g_CurrentAction->displayActionIndex = index;
    } else if (g_CurrentAction->absoluteActionIndex < LIMIT_START) {
        attackData = &g_AttackTable[g_CurrentAction->absoluteActionIndex];
        if (g_CurrentAction->absoluteActionIndex >= ENEMY_SKILL_END) {
            u8 animId = g_BattleKernelAttackAnims[g_CurrentAction->absoluteActionIndex - ENEMY_SKILL_END];
            if (animId != 0xFF) {
                g_CurrentAction->animId = animId;
            }
            g_CurrentAction->enabledMagicIndex = MAGIC_SLOT_NONE;
        }
    } else if (g_CurrentAction->actorSlot < NUM_PARTY) {
        s32 charId = g_BattleData.actors[g_CurrentAction->actorSlot].charId;
        BattleLimitData* limits = &g_ActiveCharacters[g_CurrentAction->actorSlot].limits;
        for (i = 0; i < LEN(limits->limitId); i++) {
            s32 limitId = limits->limitId[i];
            if (LIMIT_START + limitId == g_CurrentAction->absoluteActionIndex) {
                s32 count = 0;
                for (j = 0; j < NUM_CHARACTER_LIMITS; j++) {
                    s32 cmdId = SysGetLimitCmdId(charId, j);
                    if (cmdId != LIMIT_CMD_NONE) {
                        if (cmdId == limitId) {
                            break;
                        }
                        count++;
                    }
                }

                attackData = &limits->limitData[i];
                g_CurrentAction->animId = count + ANIM_LIMITS;
                break;
            }
        }
    }

    if (attackData == NULL) {
        SysSetEngineErrorCode(BATTLE_ERROR_NO_ATTACK);
        return;
    }

    // Queued by BattleExpireDeathSentence
    if (g_CurrentAction->queuedCmdIndex == CMD_MAGIC &&
        g_CurrentAction->absoluteActionIndex == ATTACK_ID_DEATH_SENTENCE) {
        isDeathSentenceExpiry = 1;
    }

    // The menu slot overrides the kernel cost and spends charges before
    // BattleCheckActionBlocked sees Silence, Frog or an MP shortage.
    if (g_CurrentAction->enabledMagicIndex != MAGIC_SLOT_NONE && !(g_CurrentAction->actionFlags & ACTION_MIMED)) {
        s32 magicIndex = g_CurrentAction->enabledMagicIndex;
        MagicRecord* magicRecord = &g_ActiveCharacters[g_CurrentAction->actorSlot].enabledMagic[magicIndex];

        g_CurrentAction->mpCost = magicRecord->mpCost;

        // Quadra spends its own charge instead of All or a summon use.
        // Its counter also decrements at 0xFF.
        if (magicRecord->quadraAttacksLeft && magicRecord->quadraLevel) {
            magicRecord->quadraAttacksLeft--;

            BattleSetQuadraMagic(magicRecord->quadraLevel);
            BattleQueueEvent(EVENT_QUEUE_MAIN, g_CurrentAction->actorSlot, MAIN_EVENT_MENU_LIST_FLAGS,
                             MENU_LIST_DIRTY_MAGIC | MENU_LIST_DIRTY_SUMMON);
        } else if (g_CurrentAction->cmdIndex == CMD_SUMMON) {
            if (magicRecord->allAttacksLeft) {
                BattleSpendSpellUse(magicRecord, MENU_LIST_DIRTY_SUMMON);
            } else {
                g_CurrentAction->failReasonTextId = BATTLE_TEXT_SUMMON_DEPLETED;
            }
        } else if (g_CurrentAction->actionFlags & ACTION_MULTI_TARGET) {
            if (magicRecord->allAttacksLeft) {
                BattleSpendSpellUse(magicRecord, MENU_LIST_DIRTY_MAGIC);
            } else if (attackData->targetFlags & TARGET_TOGGLE_MULTIPLE) {
                g_CurrentAction->actionFlags |= ACTION_ALL_USED_UP;
            }
        }

        if (g_BattleWork.currentAction.priority >= PRIORITY_LIMIT && !(g_CurrentAction->actionFlags & ACTION_MIMED)) {
            g_CurrentAction->materiaEffects = magicRecord->materiaEffectFlags;
        }
    }

    if (!isDeathSentenceExpiry) {
        if (g_CurrentAction->actorSlot >= START_ENEMY) {
            SceneEnemy* enemy = &g_BattleWork.enemy[g_CurrentAction->enemyTypeIndex];

            for (i = 0; i < LEN(enemy->attackID); i++) {
                if (g_CurrentAction->absoluteActionIndex == enemy->attackID[i]) {
                    g_CurrentAction->animId = enemy->actionAnimeIdx[i];
                    cameraId = enemy->cameraMovementIDs[i];
                    break;
                }
            }

            if (i == LEN(enemy->attackID)) {
                SysSetEngineErrorCode(BATTLE_ERROR_NO_ATTACK);
                return;
            }
        }
    } else {
        g_CurrentAction->animId = ANIM_SELF_EFFECT;
    }

    if (g_CurrentAction->mpCost < 0) {
        g_CurrentAction->mpCost = attackData->mpCost;
    }

    if (g_BattleWork.currentAction.priority == PRIORITY_FOLLOW_UP || (g_CurrentAction->actionFlags & ACTION_MIMED)) {
        g_CurrentAction->mpCost = 0;
    }

    g_CurrentAction->attackPercent = attackData->accuracyRate;
    g_CurrentAction->formulaIds = attackData->damageCalcID;
    g_CurrentAction->elements = (attackData->elements == 0xFFFF) ? 0 : attackData->elements;
    g_CurrentAction->power = attackData->strength;
    g_CurrentAction->impactAnimId = attackData->impactAnimID;

    BattleSetDefaultTargetFlags(attackData->targetFlags);

    if (g_CurrentAction->cmdIndex == CMD_LIMIT) {
        // The final duel has its own camera
        cameraId = attackData->cameraIDs[(g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY) >> 3];
    }

    if (cameraId == 0xFFFF) {
        g_CurrentAction->cameraIdSingle = attackData->cameraIDs[BATTLE_ATK_CAMERA_SINGLE];
        g_CurrentAction->cameraIdMulti = attackData->cameraIDs[BATTLE_ATK_CAMERA_MULTI];
    } else {
        g_CurrentAction->cameraIdSingle = cameraId;
        g_CurrentAction->cameraIdMulti = cameraId;
    }

    if (attackData->impactEffectID != 0xFF) {
        g_CurrentAction->impactEffectId = attackData->impactEffectID;
    }

    g_CurrentAction->attackEffectId = attackData->attackEffectID;
    g_CurrentAction->attackFlags = attackData->attackFlags;
    g_CurrentAction->impactSfxIds[0] = attackData->impactSfxID;
    g_CurrentAction->impactSfxIds[1] = attackData->impactSfxID;
    g_CurrentAction->impactSfxIds[2] = attackData->impactSfxID;

    if (!(g_CurrentAction->attackFlags & ATTACK_MAGICAL) &&
        (g_BattleState.combatant[g_CurrentAction->actorSlot].status & STATUS_DARKNESS)) {
        g_CurrentAction->attackPercent >>= 1;
    }

    BattleSetActionStatusChange(attackData->statusChange, attackData->statuses);

    if (isDeathSentenceExpiry) {
        g_BattleState.combatant[g_CurrentAction->actorSlot].status &= ~STATUS_D_SENTENCE;
    }

    BattleSetActionEffect(attackData->additionalEffects, attackData->effectsModifier);
}

void BattleActionLoadItem(void) {
    ItemRecord* atk;
    u16 elements;

    g_CurrentAction->attackPercent = 255;
    atk = &g_ItemTable[g_CurrentAction->absoluteActionIndex];
    g_CurrentAction->formulaIds = atk->damageCalcID;
    g_CurrentAction->power = atk->strength;
    elements = atk->elements;
    if (elements != 0xFFFF) {
        g_CurrentAction->elements = elements;
    }
    g_CurrentAction->cameraIdSingle = atk->cameraID;
    g_CurrentAction->cameraIdMulti = atk->cameraID;
    g_CurrentAction->attackEffectId = atk->attackEffectID;
    g_CurrentAction->attackFlags = atk->attackFlags;
    BattleSetDefaultTargetFlags(atk->targetFlags);
    BattleSetActionStatusChange(atk->statusChange, atk->statuses);
    BattleSetActionEffect(atk->additionalEffects, atk->effectsModifier);
}

#define WEAPON_STATUS_CHANGE 5 // see BattleSetActionStatusChange: inflicts, chance 5 * 4 = 20

void BattleActionLoadWeapon(void) {
    BattleUnitAttackSetup* attackSetup;
    s32 i;

    g_CurrentAction->power = NORMAL_WEAPON_POWER;

    if (g_CurrentAction->actorSlot < NUM_PARTY) {
        attackSetup = &g_BattleWork.setup[g_CurrentAction->actorSlot];
        g_CurrentAction->attackEffectId = attackSetup->attackEffectId;
        g_CurrentAction->formulaIds = attackSetup->damageFormulaId;
        g_CurrentAction->attackPercent = attackSetup->hitChance;
        g_CurrentAction->impactEffectId = attackSetup->impactEffectId;
        g_CurrentAction->elements = attackSetup->attackElement;

        BattleSetActionStatusChange(WEAPON_STATUS_CHANGE, attackSetup->attackStatusMask);

        if (g_CurrentAction->cameraIdSingle == 0xFFFF) {
            g_CurrentAction->cameraIdSingle = attackSetup->cameraMovementId;
        }

        if (g_CurrentAction->cameraIdMulti == 0xFFFF) {
            g_CurrentAction->cameraIdMulti = attackSetup->cameraMovementId;
        }

        g_CurrentAction->attackFlags = attackSetup->attackFlags;
        BattleSetDefaultTargetFlags(attackSetup->targetFlags);

        for (i = 0; i < LEN(attackSetup->attackSound); i++) {
            g_CurrentAction->impactSfxIds[i] = attackSetup->attackSound[i];
        }

        g_CurrentAction->elements |= g_ActiveCharacters[g_CurrentAction->actorSlot].physicalAttackElements;
    }

    if (g_BattleState.combatant[g_CurrentAction->actorSlot].status & STATUS_DARKNESS) {
        g_CurrentAction->attackPercent >>= 1;
    }

    if (g_BattleState.combatant[g_CurrentAction->actorSlot].status & STATUS_FROG) {
        g_CurrentAction->impactSfxIds[0] = SFX_16B;
        g_CurrentAction->impactSfxIds[1] = SFX_16C;
        g_CurrentAction->impactSfxIds[2] = SFX_SWORD_MISS;
        g_CurrentAction->impactEffectId = 0;
    }

    if (g_BattleWork.turn[g_CurrentAction->actorSlot].prevHP == LUCKY_7777) {
        g_CurrentAction->elements = 0;
        g_CurrentAction->statusChanges[STATUS_INFLICT] = 0;
        g_CurrentAction->statusChanges[STATUS_CURE] = 0;
        g_CurrentAction->statusChanges[STATUS_TOGGLE] = 0;
    }
}

void BattleQueueCurrentActionEffect(void) {
    BattleActionQueueEntry* entry;
    BattleQueueTargetEntry* target;

    if (g_CurrentAction->animId >= 0) {
        entry = BattleActionQueueAlloc();
        entry->actorSlot = g_CurrentAction->actorSlot;
        entry->type = g_CurrentAction->queueEntryType;
        entry->animId = g_CurrentAction->animId;
        entry->cmdIndex = g_CurrentAction->cmdIndex;
        entry->attackEffectId = g_CurrentAction->attackEffectId;
        entry->cameraId = g_CurrentAction->cameraIdSingle;
        entry->reserved4 = 0;
        target = BattleQueueTargetAlloc();
        target->targetSlot = g_CurrentAction->actorSlot;
        target->sourceSlot = g_CurrentAction->actorSlot;
        target->hurtAnimId = 0;
        target->flags = 0;
        BattleEndQueueTargets();
    }
}

void BattleAction4xCut(void) { g_CurrentAction->sequenceLength = 4; }

void BattleActionRunScript(void) {
    s32 i;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_CurrentAction->allowedTargetsMask >> i) & 1) {
            BattleRunUnitScript(i, g_CurrentAction->relativeActionIndex, PRIORITY_REACTION);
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

void BattleActionEnemyDeath(void) {
    u16 allowedTargetsMask;

    // Don't continue if this actor is a party member
    if (g_CurrentAction->actorSlot < NUM_PARTY) {
        g_CurrentAction->animId = -1;
    } else {
        g_CurrentAction->queuedCmdIndex = CMD_ATTACK;
        g_CurrentAction->targetFlags = 0;
        allowedTargetsMask = BattleOpcodeGetRndBit(g_CurrentAction->allowedTargetsMask);
        g_CurrentAction->allowedTargetsMask = allowedTargetsMask;
        g_CurrentAction->actorSlot = SysGetHighestBitNumber(allowedTargetsMask);
        g_CurrentAction->animId = ANIM_KILLED;
    }
}

static s32 BattleUnitGetFirstAffinityIndex(s32 unitSlot, s32 elementMask, s32 statusMask);

// Sense command handler
void BattleActionSense(void) {
    s32 weakElemMasks[NUM_BATTLE_ACTOR];
    s32 sensedEnemyIds[NUM_ENEMY_TYPES];
    u16 msgArgs[4];
    s32 targetMask = g_CurrentAction->allowedTargetsMask;
    s32 msgDelay = 32;
    s32 numWeaknesses = 0;
    s32 numTargets = 0;
    s32 totalMsgs;
    s32 msgTime;
    s32 msgId;
    s32 enemyId;
    s32 i;
    s32 j;

    for (i = 0; i < LEN(sensedEnemyIds); i++) {
        sensedEnemyIds[i] = -1;
    }

    // Targets with 30000 or more max HP are immune to sense
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (((targetMask >> i) & 1) && g_BattleState.combatant[i].maxHP >= 30000) {
            targetMask &= ~(1 << i);
        }
    }

    if (!targetMask) {
        BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_SENSE_FAILED, msgDelay, msgArgs);
        return;
    }

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        weakElemMasks[i] = 0;
        if (!((targetMask >> i) & 1)) {
            continue;
        }

        enemyId = g_BattleState.combatant[i].enemyId;
        for (j = 0; j < LEN(sensedEnemyIds); j++) {
            if (enemyId == sensedEnemyIds[j]) {
                break;
            }
        }

        // Weaknesses are listed once per enemy type, for the first target of
        // each type. Bit j of weakElemMasks is element j (16 elements).
        if (j == LEN(sensedEnemyIds)) {
            for (j = 0; j < LEN(sensedEnemyIds); j++) {
                if (sensedEnemyIds[j] == -1) {
                    sensedEnemyIds[j] = enemyId;
                    break;
                }
            }

            for (j = 0; j < 16; j++) {
                // Death, sure hit and double damage count as a weakness
                if (BattleUnitGetFirstAffinityIndex(i, 1 << j, 0) < AFFINITY_TYPE_NORMAL) {
                    numWeaknesses++;
                    weakElemMasks[i] |= 1 << j;
                }
            }
        }

        numTargets++;
    }

    // Split the display time (60 frames, 90 for several targets) across all messages
    msgTime = numTargets >= 2 ? 90 : 60;
    totalMsgs = numTargets * 2 + numWeaknesses;

    if (totalMsgs) {
        msgTime /= totalMsgs;
    }

    if (msgTime < 4) {
        msgTime = 4;
    }

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (!((targetMask >> i) & 1)) {
            continue;
        }

        BattleQueueEvent(EVENT_QUEUE_MAIN, i, MAIN_EVENT_SENSED, 0);

        msgArgs[0] = i;
        msgArgs[1] = -1;
        if (g_BattleWork.turn[i].nameLetterIndex != 0xFF) {
            msgArgs[1] = g_BattleWork.turn[i].nameLetterIndex;
        }
        msgArgs[2] = g_BattleState.combatant[i].level;

        BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_SENSE_NAME_LEVEL, msgDelay, msgArgs);

        // Only the first message of each target has a sound. It's an on/off switch: the
        // message always plays the same one
        BattleSetLastMsgTimeAndSfx(msgTime, SFX_2D7);

        msgArgs[0] = g_BattleState.combatant[i].curHP;
        msgArgs[1] = g_BattleState.combatant[i].maxHP;
        msgArgs[2] = g_BattleState.combatant[i].curMP;
        msgArgs[3] = g_BattleState.combatant[i].maxMP;

        msgId = BATTLE_TEXT_SENSE_HP;
        if (g_BattleState.combatant[i].maxMP) {
            msgId = BATTLE_TEXT_SENSE_HP_MP;
        }

        BattleAddStringToDisplay(g_CurrentAction->actorSlot, msgId, 1, msgArgs);
        BattleSetLastMsgTimeAndSfx(msgTime, 0);

        for (j = 0; j < 16; j++) {
            if ((weakElemMasks[i] >> j) & 1) {
                msgArgs[0] = BATTLE_TEXT_ELEMENT_NAMES_START + j;

                BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_WEAK_AGAINST_ELEMENT, 1, msgArgs);
                BattleSetLastMsgTimeAndSfx(msgTime, 0);
            }
        }

        msgDelay = 1;
    }
}

// Mime command handler
void BattleActionMime(void) {
    s32 unitSlot = g_CurrentAction->actorSlot;
    s32 copiesQueued = 0;
    s32 charId;
    s32 textId = -1;
    u16 msgArgs[2];
    s32 animId = ANIM_STEP_FORWARD;
    s32 attackIndex;
    s32 cmdIndex;
    u16 targetMask;
    s32 priority;
    s32 i;
    s32 limitSlot;

    msgArgs[0] = unitSlot;
    charId = g_BattleData.actors[unitSlot].charId;

    for (i = 0; i < LEN(g_BattleWork.postExecAction); i++) {
        g_BattleWork.party[unitSlot].mimeContexts[i] = MIME_CONTEXT_EMPTY;
        if (g_BattleWork.postExecAction[i].unitSlot == -1) {
            continue;
        }

        attackIndex = (s16)g_BattleWork.postExecAction[i].attackIndex;
        targetMask = g_BattleWork.postExecAction[i].targetMask;
        cmdIndex = g_BattleWork.postExecAction[i].cmdIndex & CMD_INDEX_MASK;
        if (cmdIndex == CMD_MIME) {
            continue;
        }

        if (cmdIndex == CMD_LIMIT) {
            // Only a Limit in the mimic's own list can be copied.
            for (limitSlot = 0; limitSlot < NUM_CHARACTER_LIMITS; limitSlot++) {
                if (SysGetLimitCmdId(charId, limitSlot) == attackIndex) {
                    break;
                }
            }

            if (limitSlot == NUM_CHARACTER_LIMITS) {
                textId = BATTLE_TEXT_CANNOT_MIMIC;
                animId = ANIM_EFFECT_WAIT;
                g_CurrentAction->displayActionIndex = attackIndex;
                msgArgs[1] = LIMIT_START + attackIndex;
                continue;
            }
        }

#ifdef MIME_CHAINED_TURNS
        priority = g_BattleWork.currentQueuePriority;
        if (priority != PRIORITY_COUNTER) {
            priority = PRIORITY_MIME;
        }

        g_BattleMimedActionsLeft++;

        BattleQueueImmediateAction(unitSlot, priority, cmdIndex | CMD_FLAG_MIMED, attackIndex, targetMask);
#else
        BattleQueueImmediateAction(unitSlot, PRIORITY_MIME, cmdIndex | CMD_FLAG_MIMED, attackIndex, targetMask);
#endif
        copiesQueued++;
        g_BattleWork.party[unitSlot].mimeContexts[i] = g_BattleWork.postExecContext[i];
    }

    // Only show a failure if neither history slot produced a copy.
    if (copiesQueued != 0) {
        return;
    }

    if (textId == -1) {
        textId = BATTLE_TEXT_USELESS_IMITATION;
    }

    BattleQueueActorAnim(animId);
    BattleAddStringToDisplay(unitSlot, textId, 1, msgArgs);

    if (animId == ANIM_STEP_FORWARD) {
        BattleQueueActorAnim(ANIM_IDLE);
        BattleQueueActorAnim(ANIM_STEP_BACK);
    }
}

void BattleActionFlash(void) {
    g_CurrentAction->statusChangeChance = 255;
    g_CurrentAction->formulaIds = FORMULA_IDS(11, DMG_FORMULA_NONE);
    g_CurrentAction->statusChanges[STATUS_INFLICT] |= STATUS_DEATH;
    g_CurrentAction->attackPercent >>= 1;
}

// Deathblow cuts only the weapon's At%. Dexterity and both Df% terms enter
// later, at full strength. Physical damage forces the critical after the roll.
void BattleActionDeathblow(void) {
    g_CurrentAction->attackFlags &= ~ATTACK_NO_SURE_CRITICAL;
    g_CurrentAction->attackPercent /= 3;
}

// Morph changes power before the defence calculation and rounding.
void BattleActionMorph(void) { g_CurrentAction->power = NORMAL_WEAPON_POWER / 8; }

void BattleActionSetWeaponTargets(void) {
    BattleSetDefaultTargetFlags(g_BattleWork.setup[g_CurrentAction->actorSlot].targetFlags);
}

static void BattleSetDefaultTargetFlags(s32 targetFlags) {
    if (g_CurrentAction->targetFlags == TARGET_FLAGS_UNSET) {
        g_CurrentAction->targetFlags = targetFlags;
    }
}

static void BattleSetActionEffect(s32 effectId, s32 effectModifier) {
    g_CurrentAction->effectId = -1;
    if (effectId != 0xFF) {
        g_CurrentAction->effectId = effectId;
        g_CurrentAction->effectModifier = effectModifier;
        BattleApplyActionEffect(EFFECT_PHASE_SETUP);
    }
}

// change: chance / 4 in the low six bits, kind (inflict, cure, toggle, none) in the top two
static void BattleSetActionStatusChange(u32 change, s32 statusMask) {
    u8 unused[8]; // the original has a stack frame that nothing uses
    BattleCurrentAction* act = g_CurrentAction;
    s32 kind = change >> 6;
    s32 chance;
    s32 mask;

    act->statusChanges[STATUS_INFLICT] = 0;
    act->statusChanges[STATUS_CURE] = 0;
    act->statusChanges[STATUS_TOGGLE] = 0;

    if (kind < STATUS_NO_CHANGE) {
        chance = (change & 0x3F) * 4;
        mask = STATUS_IMPRISONED;
        if (statusMask < 0) {
            act->statusChanges[STATUS_INFLICT] = mask;
            g_BattleWork.imprisonedType = statusMask & 3;
        } else {
            mask = statusMask;
            act->statusChangeChance = chance;
            act->statusChanges[kind] = mask;
        }
    }
}

static void BattleReloadAttackData(void) { BattleActionLoadAttack(); }

// Quadra Magic carries out the action level + 3 times in all, at most 8
void BattleSetQuadraMagic(s32 level) {
    g_CurrentAction->quadraLevel = level;
    g_CurrentAction->quadraHitsLeft = level + 3;
    if (g_CurrentAction->quadraHitsLeft > MAX_QUADRA_CASTS) {
        g_CurrentAction->quadraHitsLeft = MAX_QUADRA_CASTS;
    }
}

static void BattleResolveCaitSithSlotsResult(void);
static void BattleApplyCaitSithTransform(void);
static void BattleApplyStatusCountDmgBonus(void);
static void BattleApplyNearDeathDmgBonus(void);
static void BattleApplyKoAllyDmgBonus(void);
static void BattleAddStatMult(s32 unitSlot, s32 deltaPct, s32 statMask);

// Additional attack effects
//
// The same effect can run during setup, for each hit and at the end of the
// action. For example, Odin ejects each enemy he hits and only uses Gunge Lance
// if he missed them all. The callers ignore the return value, which can be unset.
s32 BattleApplyActionEffect(s32 effectPhase) {
    // Phases in which each effect has work to do, indexed by effectId
    static const u16 effectPhaseMasks[] = {
        /* RANDOM_HITS */ 1 << EFFECT_PHASE_SETUP,
        /* GUNGE_LANCE */ 1 << EFFECT_PHASE_SETUP | 1 << EFFECT_PHASE_AFTER_DAMAGE | 1 << EFFECT_PHASE_LANDED_HIT |
            1 << EFFECT_PHASE_ACTION_END,
        /* FAT_CHOCOBO */ 1 << EFFECT_PHASE_SETUP,
        /* VINCENT_TRANSFORM */ 1 << EFFECT_PHASE_ACTION_END,
        /* BACK_ATTACK */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* ESCAPE */ 1 << EFFECT_PHASE_SETUP | 1 << EFFECT_PHASE_ACTION_END,
        /* STEAL_GIL */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* STEAL_ITEM */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* TOY_BOX */ 1 << EFFECT_PHASE_SETUP,
        /* SAME_LEVEL */ 1 << EFFECT_PHASE_AFTER_FORMULA,
        /* STATUS_COUNT */ 1 << EFFECT_PHASE_AFTER_FORMULA,
        /* NEAR_DEATH */ 1 << EFFECT_PHASE_AFTER_FORMULA,
        /* KO_ALLIES */ 1 << EFFECT_PHASE_AFTER_FORMULA,
        /* TARGET_LEVEL */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* REVIVE_PARTY */ 1 << EFFECT_PHASE_ACTION_END,
        /* SLOTS */ 1 << EFFECT_PHASE_SETUP,
        /* CAIT_SITH_TRANSFORM */ 1 << EFFECT_PHASE_SETUP | 1 << EFFECT_PHASE_ACTION_END,
        /* REMOVE_PLAYER */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* BLOW_AWAY */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* TIFA_REELS */ 1 << EFFECT_PHASE_SETUP,
        /* FILL_LIMITS */ 1 << EFFECT_PHASE_ACTION_END,
        /* TARGET_STATS */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* ACTOR_EVADE */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* ACTOR_ATTACK */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* FOLLOW_UP_SAME */ 1 << EFFECT_PHASE_LANDED_HIT | 1 << EFFECT_PHASE_ACTION_END,
        /* SWITCH_ROW */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* FOLLOW_UP_OTHERS */ 1 << EFFECT_PHASE_ACTION_END,
        /* ENEMY_ESCAPE */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* TARGET_DEFENCE */ 1 << EFFECT_PHASE_LANDED_HIT,
        /* BRING_BACK */ 1 << EFFECT_PHASE_SETUP | 1 << EFFECT_PHASE_LANDED_HIT,
        /* POWER_FROM_HP */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* POWER_FROM_MP */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* POWER_FROM_AP */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* POWER_FROM_KILLS */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* POWER_FROM_LIMIT */ 1 << EFFECT_PHASE_BEFORE_FORMULA,
        /* REMOVE_ENEMY */ 1 << EFFECT_PHASE_AFTER_DAMAGE | 1 << EFFECT_PHASE_LANDED_HIT,
    };

    const s32 attackStatsMask = 1 << STAT_MULT_PHYS_ATTACK | 1 << STAT_MULT_MAG_ATTACK;
    const s32 defenceStatsMask = 1 << STAT_MULT_PHYS_DEFENCE | 1 << STAT_MULT_MAG_DEFENCE;
    BattlePartyWork* party;
    s32 actorSlot;
    s32 i;
    s32 j;

    if (g_CurrentAction->effectId == -1) {
        return;
    }

    if (!((effectPhaseMasks[g_CurrentAction->effectId] >> effectPhase) & 1)) {
        return 0;
    }

    actorSlot = g_CurrentAction->actorSlot;
    party = &g_BattleWork.party[actorSlot];

    switch (g_CurrentAction->effectId) {
    case ACTION_EFFECT_RANDOM_HITS:
        g_CurrentAction->multiHitsLeft = g_CurrentAction->effectModifier;
        break;
    case ACTION_EFFECT_GUNGE_LANCE:
        switch (effectPhase) {
        case EFFECT_PHASE_SETUP:
            g_CurrentAction->actionFlags |= ACTION_SHOW_MISS;
            break;
        case EFFECT_PHASE_AFTER_DAMAGE:
            if (g_CurrentAction->affinityFlags & AFFINITY_FULL_CURE) {
                g_CurrentAction->hitFlags |= ACTION_MISS;
            }
            break;
        case EFFECT_PHASE_LANDED_HIT:
            if (g_CurrentAction->targetSlot >= START_ENEMY) {
                g_BattleWork.ejectedUnitMask |= 1 << g_CurrentAction->targetSlot;
            }
            break;
        case EFFECT_PHASE_ACTION_END:
            if (!g_CurrentAction->landedHitCount) {
                g_CurrentAction->displayActionIndex = ATTACK_ID_GUNGE_LANCE;
                g_CurrentAction->sequenceLength++;

                BattleRestoreActionQueuePos();
                BattleAddSequenceAction(g_CurrentAction->displayActionIndex);
            }
            break;
        }
        break;
    case ACTION_EFFECT_FAT_CHOCOBO:
        if ((u8)SysGetRandomByteFromTable() < g_CurrentAction->effectModifier) {
            g_CurrentAction->absoluteActionIndex = ATTACK_ID_FAT_CHOCOBO;
            g_CurrentAction->displayActionIndex = ATTACK_ID_FAT_CHOCOBO;
            BattleReloadAttackData();
        }
        break;
    case ACTION_EFFECT_VINCENT_TRANSFORM:
        BattleApplyVincentLimitTransform();
        break;
    case ACTION_EFFECT_BACK_ATTACK: {
        u32 stateFlags = g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags;

        g_CurrentAction->facingFlags &= ~FACING_BACK_ATTACK;
        g_CurrentAction->damageFlags &= ~DAMAGE_CRITICAL;
        // bit 7 is UNIT_FACING_REVERSED
        if (((stateFlags >> 7) & 1) == g_CurrentAction->effectModifier) {
            g_CurrentAction->facingFlags |= FACING_BACK_ATTACK;
        }
        break;
    }
    case ACTION_EFFECT_ESCAPE:
        switch (effectPhase) {
        case EFFECT_PHASE_SETUP:
            if (!(g_BattleData.activeEncounter.setup.flags & SETUP_CAN_ESCAPE)) {
                g_CurrentAction->failReasonTextId = BATTLE_TEXT_CANNOT_ESCAPE;
            }
            break;
        case EFFECT_PHASE_ACTION_END:
            g_BattleState.cycleFlags |= BATTLE_END_ESCAPE_EFFECT;
            break;
        }
        break;
    case ACTION_EFFECT_STEAL_GIL:
        if (g_CurrentAction->targetSlot < NUM_PARTY) {
            u16 gil = g_CurrentAction->characterLevel * 20;
            if (Savemap.gil < gil) {
                gil = Savemap.gil;
            }

            if (gil && g_BattleState.combatant[actorSlot].stolenGil + gil < 0xFFFF) {
                g_BattleState.combatant[actorSlot].stolenGil += gil;
                Savemap.gil -= gil;
                BattleAddStringToDisplay(actorSlot, BATTLE_TEXT_GIL_STOLEN, 1, &gil);
            }
        }

        if (g_CurrentAction->power == 0) {
            g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
            g_CurrentAction->hurtAnimId = g_BattleState.combatant[g_CurrentAction->targetSlot].hurtActionId;
        }
        break;
    case ACTION_EFFECT_STEAL_ITEM:
        if (g_BattleState.combatant[actorSlot].stolenItem == ITEM_NONE && g_CurrentAction->targetSlot < NUM_PARTY) {
            BattleQueueEvent(EVENT_QUEUE_VSYNC, actorSlot, VSYNC_EVENT_STEAL_PARTY_ITEM, 0);
        }

        if (g_CurrentAction->power == 0) {
            g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
            g_CurrentAction->hurtAnimId = g_BattleState.combatant[g_CurrentAction->targetSlot].hurtActionId;
        }
        break;
    case ACTION_EFFECT_TOY_BOX:
        g_CurrentAction->power = (u8)SysGetRandomByteRange(7);
        g_CurrentAction->attackEffectId += g_CurrentAction->power;
        g_CurrentAction->power = (g_CurrentAction->power + 4) * 8;
        break;
    case ACTION_EFFECT_SAME_LEVEL:
        if (g_CurrentAction->characterLevel == g_CurrentAction->targetLevel) {
            g_CurrentAction->damage *= 8;
        }
        break;
    case ACTION_EFFECT_STATUS_COUNT:
        BattleApplyStatusCountDmgBonus();
        break;
    case ACTION_EFFECT_NEAR_DEATH:
        BattleApplyNearDeathDmgBonus();
        break;
    case ACTION_EFFECT_KO_ALLIES:
        BattleApplyKoAllyDmgBonus();
        break;
    case ACTION_EFFECT_TARGET_LEVEL: {
        // A3 uses the mean level of all selected enemies, even on a single hit.
        s32 levelSum = 0;
        s32 targetCount = 0;
        s32 enemySlot;

        for (enemySlot = START_ENEMY; enemySlot < NUM_BATTLE_ACTOR; enemySlot++) {
            if ((g_CurrentAction->allowedTargetsMask >> enemySlot) & 1) {
                targetCount++;
                levelSum += g_BattleState.combatant[enemySlot].level;
            }
        }

        if (targetCount) {
            levelSum /= targetCount;
        }
        g_CurrentAction->power = levelSum;
        break;
    }
    case ACTION_EFFECT_REVIVE_PARTY:
        for (i = 0; i < NUM_PARTY; i++) {
            if (g_BattleState.combatant[i].status & STATUS_DEATH) {
                g_BattleState.combatant[i].status &= ~STATUS_DEATH;
                g_BattleState.combatant[i].curHP = g_BattleState.combatant[i].maxHP;
            }
        }
        break;
    case ACTION_EFFECT_SLOTS:
        BattleResolveCaitSithSlotsResult();
        break;
    case ACTION_EFFECT_CAIT_SITH_TRANSFORM:
        switch (effectPhase) {
        case EFFECT_PHASE_SETUP: {
            s32 count = 0;

            for (i = 0; i < NUM_PARTY; i++) {
                if (g_BattleState.combatant[i].actorId != -1) {
                    count++;
                }
            }
            if (count < 2) {
                g_CurrentAction->failReasonTextId = BATTLE_TEXT_FAIL_UNION;
            }
            break;
        }
        case EFFECT_PHASE_ACTION_END:
            BattleApplyCaitSithTransform();
            break;
        }
        break;
    case ACTION_EFFECT_REMOVE_PLAYER:
        if (g_CurrentAction->targetSlot < NUM_PARTY) {
            BattleQueueEvent(EVENT_QUEUE_MAIN, g_CurrentAction->targetSlot, MAIN_EVENT_REMOVE_PLAYERS,
                             1 << g_CurrentAction->targetSlot);
        }

        g_CurrentAction->hurtAnimId = BattleGetHurtAnimScript();
        break;
    case ACTION_EFFECT_BLOW_AWAY: {
        s32 targetMask = 1 << g_CurrentAction->targetSlot;

        if (g_CurrentAction->targetSlot < NUM_PARTY) {
            BattleQueueEvent(EVENT_QUEUE_MAIN, g_CurrentAction->targetSlot, MAIN_EVENT_REMOVE_PLAYERS, targetMask);
        }

        g_BattleWork.escapedUnitMask |= targetMask;
        g_CurrentAction->hurtAnimId = BattleGetHurtAnimScript();
        break;
    }
    case ACTION_EFFECT_TIFA_REELS: {
        s32 charId;
        s32 learnedLimits;
        s32 firstLimitId;
        s32 limitId;
        s32 reel;

        g_CurrentAction->allowedTargetsMask = 0;
        g_CurrentAction->sequenceLength = 0;

        charId = g_BattleData.actors[actorSlot].charId;
        learnedLimits = g_BattleWork.party[actorSlot].partyMember->limit_learn;
        firstLimitId = SysGetLimitCmdId(charId, 0);
        for (i = 0; i < LEN(g_BattleData.tifaReels); i++) {
            reel = g_BattleData.tifaReels[i];

            // Take the next learned limit: the lowest bit still set in learnedLimits
            limitId = LIMIT_CMD_NONE;
            for (j = 0; j < NUM_CHARACTER_LIMITS; j++) {
                if ((learnedLimits >> j) & 1) {
                    limitId = SysGetLimitCmdId(charId, j);
                    learnedLimits &= ~(1 << j);
                    break;
                }
            }

            limitId -= firstLimitId;
            if (reel != TIFA_REEL_MISS && limitId < NUM_TIFA_REELS) {
                limitId += ATTACK_ID_TIFA_LIMITS;
                if (reel >= TIFA_REEL_YEAH) {
                    limitId |= SEQUENCE_ACTION_CRITICAL;
                }

                BattleAddSequenceAction(limitId);
                g_CurrentAction->sequenceLength++;
            }
        }

        g_CurrentAction->actionFlags |= ACTION_END_POSE;
        break;
    }
    case ACTION_EFFECT_FILL_LIMITS:
        for (i = 0; i < NUM_PARTY; i++) {
            if (actorSlot != i) {
                g_BattleWork.party[i].limitBar = LIMIT_GAUGE_FULL;
            }
        }
        break;
    case ACTION_EFFECT_TARGET_STATS:
        BattleAddStatMult(g_CurrentAction->targetSlot, g_CurrentAction->effectModifier - 100,
                          attackStatsMask | defenceStatsMask);
        break;
    case ACTION_EFFECT_ACTOR_EVADE:
        BattleAddStatMult(actorSlot, g_CurrentAction->effectModifier - 100, 1 << STAT_MULT_PHYS_EVADE);
        break;
    case ACTION_EFFECT_ACTOR_ATTACK:
        BattleAddStatMult(actorSlot, g_CurrentAction->effectModifier - 100, 1 << STAT_MULT_PHYS_ATTACK);
        break;
    case ACTION_EFFECT_FOLLOW_UP_SAME:
        switch (effectPhase) {
        case EFFECT_PHASE_LANDED_HIT:
            if (g_CurrentAction->targetSlot >= START_ENEMY) {
                g_BattleWork.ejectedUnitMask |= 1 << g_CurrentAction->targetSlot;
            }
            break;
        case EFFECT_PHASE_ACTION_END:
            g_CurrentAction->displayActionIndex = g_CurrentAction->effectModifier;
            g_CurrentAction->sequenceTargetsMask = g_CurrentAction->allowedTargetsMask;
            g_CurrentAction->sequenceLength++;

            BattleAddSequenceAction(g_CurrentAction->displayActionIndex);
            g_CurrentAction->actionFlags |= ACTION_SKIP_DEAD_TARGETS | ACTION_KEEP_CAMERA;
            break;
        }
        break;
    case ACTION_EFFECT_SWITCH_ROW:
        if (BattleCanChangeRow() && g_CurrentAction->targetSlot < NUM_PARTY) {
            g_CurrentAction->hurtAnimId =
                (g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags & UNIT_BACK_ROW) ? ANIM_TO_FRONT_ROW
                                                                                                  : ANIM_TO_BACK_ROW;
            g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags ^= UNIT_BACK_ROW;
        }
        break;
    case ACTION_EFFECT_FOLLOW_UP_OTHERS: {
        s32 originalTargets = g_CurrentAction->allowedTargetsMask;
        s32 teamMask = originalTargets & ALLY_TEAM_MASK ? ALLY_TEAM_MASK : ENEMY_TEAM_MASK;
        s32 otherTargets = g_BattleData.targetableMask;
        otherTargets &= ~g_BattleData.downedActors;
        otherTargets &= teamMask;
        otherTargets &= ~originalTargets;

        g_CurrentAction->sequenceTargetsMask = otherTargets;
        g_CurrentAction->sequenceLength++;
        g_CurrentAction->displayActionIndex = g_CurrentAction->effectModifier;

        BattleAddSequenceAction(g_CurrentAction->displayActionIndex);

        g_CurrentAction->actionFlags |= ACTION_SKIP_DEAD_TARGETS | ACTION_FIXED_TARGETS | ACTION_KEEP_CAMERA;
        break;
    }
    case ACTION_EFFECT_ENEMY_ESCAPE:
        if (g_CurrentAction->targetSlot >= START_ENEMY) {
            s32 bit = 1 << g_CurrentAction->targetSlot;
            g_BattleWork.escapedUnitMask |= bit;
        }
        break;
    case ACTION_EFFECT_TARGET_DEFENCE:
        BattleAddStatMult(g_CurrentAction->targetSlot, g_CurrentAction->effectModifier - 100, defenceStatsMask);
        break;
    case ACTION_EFFECT_BRING_BACK:
        switch (effectPhase) {
        case EFFECT_PHASE_SETUP:
            g_CurrentAction->actionFlags |= ACTION_TARGET_DEPARTED;
            break;
        case EFFECT_PHASE_LANDED_HIT:
            g_CurrentAction->hurtAnimId = ANIM_NO_REACTION;
            break;
        }
        break;
    // A4-A8 replace power before physical damage. In PREVIEWS and JP this
    // discards Morph's reduction. Later releases scale by the power saved
    // in BattleActionExecute, leaving the final +1 or +10 unscaled.
    case ACTION_EFFECT_POWER_FROM_HP: // HP Shout
#ifdef SCALED_WEAPON_POWER
        g_CurrentAction->power = g_CurrentAction->basePower * 3 * g_BattleWork.turn[actorSlot].prevHP /
                                     g_BattleState.combatant[actorSlot].maxHP +
                                 1;
#else
        g_CurrentAction->power =
            g_BattleWork.turn[actorSlot].prevHP * 3 * NORMAL_WEAPON_POWER / g_BattleState.combatant[actorSlot].maxHP +
            1;
#endif
        break;
    case ACTION_EFFECT_POWER_FROM_MP: // Limited Moon
#ifdef SCALED_WEAPON_POWER
        g_CurrentAction->power = g_CurrentAction->basePower * 3 * g_BattleWork.turn[actorSlot].prevMP /
                                     g_BattleState.combatant[actorSlot].maxMP +
                                 1;
#else
        g_CurrentAction->power =
            g_BattleWork.turn[actorSlot].prevMP * 3 * NORMAL_WEAPON_POWER / g_BattleState.combatant[actorSlot].maxMP +
            1;
#endif
        break;
    case ACTION_EFFECT_POWER_FROM_AP: // Missing Score
        BattleSetPowerFromWeaponMateriaAp();
        break;
    case ACTION_EFFECT_POWER_FROM_KILLS: // Death Penalty
#ifdef SCALED_WEAPON_POWER
        g_CurrentAction->power =
            (party->partyMember->kill_count / 128) * g_CurrentAction->basePower / NORMAL_WEAPON_POWER + 10;
#else
        g_CurrentAction->power = party->partyMember->kill_count / 128 + 10;
#endif
        break;
    case ACTION_EFFECT_POWER_FROM_LIMIT: // Premium Heart
#ifdef SCALED_WEAPON_POWER
        g_CurrentAction->power =
            (party->limitBarUI * (party->limitLevel + 1) >> 4) * g_CurrentAction->basePower / NORMAL_WEAPON_POWER + 1;
#else
        g_CurrentAction->power = (party->limitBarUI * (party->limitLevel + 1) >> 4) + 1;
#endif
        break;
    case ACTION_EFFECT_REMOVE_ENEMY:
        switch (effectPhase) {
        case EFFECT_PHASE_AFTER_DAMAGE:
            if (g_CurrentAction->affinityFlags & AFFINITY_FULL_CURE) {
                g_CurrentAction->hitFlags |= ACTION_MISS;
            }
            break;
        case EFFECT_PHASE_LANDED_HIT:
            if (g_CurrentAction->targetSlot >= START_ENEMY) {
                s32 bit = 1 << g_CurrentAction->targetSlot;
                g_BattleWork.ejectedUnitMask |= bit;
                g_BattleWork.turn[g_CurrentAction->targetSlot].miscFlags |= BATTLE_MISC_UNSTEALABLE;
                g_BattleState.combatant[g_CurrentAction->targetSlot].gil = 0;
            }
            break;
        }
        break;
    }

    return 0;
}

// Cait Sith's Slots: finds the combination of the three reels. The first one (three Bars) is a
// random summon, the next 6 are attacks of their own, and anything else is a Toy Box
static void BattleResolveCaitSithSlotsResult(void) {
    s32 prevAnimId;
    s32 rollSum;
    s32 comboIndex;

    comboIndex = 0;
    while (comboIndex < NUM_SLOT_COMBOS) {
        if (g_BattleData.caitSithRolls[0] == g_BattleCaitSithSlotCombos[comboIndex][0] &&
            g_BattleData.caitSithRolls[1] == g_BattleCaitSithSlotCombos[comboIndex][1] &&
            g_BattleData.caitSithRolls[2] == g_BattleCaitSithSlotCombos[comboIndex][2]) {
            break;
        }
        comboIndex++;
    }
    if (comboIndex) {
        g_CurrentAction->absoluteActionIndex = ATTACK_ID_SLOTS - 1 + comboIndex;
    } else {
        // Four rolls of 1-10 and the level pick the summon; most of the time it is one in the middle
        rollSum = 4;
        for (comboIndex = 0; comboIndex < 4; comboIndex++) {
            rollSum += SysGetRandomByteRange(10) & 0xFF;
            SysNextRndTablePos();
        }
        rollSum += g_CurrentAction->characterLevel / 21;
        rollSum /= 2;
        rollSum -= 4;
        if (rollSum < 0) {
            rollSum = 0;
        }
        if (rollSum > NUM_SUMMONS - 1) {
            rollSum = NUM_SUMMONS - 1;
        }
        g_CurrentAction->absoluteActionIndex = SUMMON_START + rollSum;
        g_CurrentAction->cmdIndex = CMD_SUMMON;
    }
    g_CurrentAction->targetFlags = TARGET_FLAGS_UNSET;
    g_CurrentAction->displayActionIndex = g_CurrentAction->absoluteActionIndex;
    prevAnimId = g_CurrentAction->animId;
    BattleReloadAttackData();
    g_CurrentAction->animId = prevAnimId;
    g_CurrentAction->mpCost = 0;
}

// Transform (Cait Sith's Slots): merges other party members into the actor. Their stats are
// averaged and adjusted by statBonusPercent; HP and MP are summed and capped.
static void BattleApplyCaitSithTransform(void) {
    // physAttack, magAttack, physDefence, magDefence, physEvade, magEvade, dexterity, luck
    static const s8 statBonusPercent[] = {100, 20, 20, 20, -20, -50, -50, 0};

    s32 actorSlot = g_CurrentAction->actorSlot;
    s32 stats[LEN(statBonusPercent)];
    s32 playerCount = 0;
    s32 totalCurHp = 0;
    s32 totalCurMp = 0;
    s32 totalMaxHp = 0;
    s32 totalMaxMp = 0;
    s32 capHp = g_BattleWork.party[actorSlot].capHP;
    s32 capMp = g_BattleWork.party[actorSlot].capMP;
    s32 i;

    for (i = 0; i < LEN(stats); i++) {
        stats[i] = 0;
    }

    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleState.combatant[i].actorId != -1) {
            stats[0] += g_BattleState.combatant[i].physAttack;
            stats[1] += g_BattleState.combatant[i].magAttack;
            stats[2] += g_BattleState.combatant[i].physDefence;
            stats[3] += g_BattleState.combatant[i].magDefence;
            stats[4] += g_BattleState.combatant[i].physEvade;
            stats[5] += g_BattleState.combatant[i].magEvade;
            stats[6] += g_BattleState.combatant[i].dexterity;
            stats[7] += g_BattleState.combatant[i].luck;

            totalCurHp += g_BattleState.combatant[i].curHP;
            totalCurMp += g_BattleState.combatant[i].curMP;
            totalMaxHp += g_BattleState.combatant[i].maxHP;
            totalMaxMp += g_BattleState.combatant[i].maxMP;

            if (actorSlot != i) {
                BattleQueueEvent(EVENT_QUEUE_MAIN, i, MAIN_EVENT_REMOVE_PLAYERS, 1 << i);
            }

            playerCount++;
            g_BattleWork.mergedPartyMask |= 1 << i;
        }
    }

    for (i = 0; i < LEN(stats); i++) {
        stats[i] /= playerCount;
        stats[i] += stats[i] * statBonusPercent[i] / 100;
        if (stats[i] > STAT_MAX) {
            stats[i] = STAT_MAX;
        }
    }

    if (capHp < totalCurHp) {
        totalCurHp = capHp;
    }
    if (capHp < totalMaxHp) {
        totalMaxHp = capHp;
    }
    if (capMp < totalCurMp) {
        totalCurMp = capMp;
    }
    if (capMp < totalMaxMp) {
        totalMaxMp = capMp;
    }

    g_BattleState.combatant[actorSlot].physAttack = stats[0];
    g_BattleState.combatant[actorSlot].magAttack = stats[1];
    g_BattleState.combatant[actorSlot].physDefence = stats[2];
    g_BattleState.combatant[actorSlot].magDefence = stats[3];
    g_BattleState.combatant[actorSlot].physEvade = stats[4];
    g_BattleState.combatant[actorSlot].magEvade = stats[5];
    g_BattleState.combatant[actorSlot].dexterity = stats[6];
    g_BattleState.combatant[actorSlot].luck = stats[7];
    g_BattleState.combatant[actorSlot].curHP = totalCurHp;
    g_BattleState.combatant[actorSlot].curMP = totalCurMp;
    g_BattleState.combatant[actorSlot].maxHP = totalMaxHp;
    g_BattleState.combatant[actorSlot].maxMP = totalMaxMp;

    BattleQueueEvent(EVENT_QUEUE_MAIN, actorSlot, MAIN_EVENT_MAX_HP_MP, 1);
    g_BattleWork.party[actorSlot].limitLevel = LIMIT_LEVEL_DISABLED; // Cannot limit while transformed
}

// Vincent's Limit Breaks; the effect modifier picks the form
void BattleApplyVincentLimitTransform(void) {
    s32 unitSlot;

    unitSlot = g_CurrentAction->actorSlot;
    g_BattleState.combatant[unitSlot].stateFlags |= UNIT_AI_CONTROLLED;
    g_BattleState.combatant[unitSlot].status &= ~(STATUS_CONFUSE | STATUS_FROG | STATUS_BERSERK);
    g_BattleWork.turn[unitSlot].miscFlags |= BATTLE_MISC_TRANSFORMED;
    BattleQueueImmediateAction(unitSlot, PRIORITY_REACTION, CMD_DEFERRED, 0, 0);
    g_BattleState.vincentLimitLevel = g_CurrentAction->effectModifier;

    switch (g_CurrentAction->effectModifier) {
    case 0: // Lvl 1. Galian Beast
        BattleAddStatMult(unitSlot, 20, 1 << STAT_MULT_PHYS_EVADE);
        BattleAddStatMult(unitSlot, 50, 1 << STAT_MULT_DEXTERITY);
        g_BattleState.combatant[unitSlot].maxHP = g_BattleState.combatant[unitSlot].maxHP * 13 / 10;
        break;
    case 1: // Lvl 2. Death Gigas
        BattleAddStatMult(unitSlot, 50, 1 << STAT_MULT_PHYS_DEFENCE);
        BattleAddStatMult(unitSlot, -70, 1 << STAT_MULT_MAG_DEFENCE);
        BattleAddStatMult(unitSlot, -20, 1 << STAT_MULT_DEXTERITY);
        g_BattleState.combatant[unitSlot].maxHP *= 2;
        break;
    case 2: // Lvl 3. Hellmasker
        BattleAddStatMult(unitSlot, 50, 1 << STAT_MULT_PHYS_DEFENCE);
        BattleAddStatMult(unitSlot, 50, 1 << STAT_MULT_PHYS_EVADE);
        break;
    case 3: // Lvl 4. Chaos
        BattleAddStatMult(unitSlot, 100, 1 << STAT_MULT_PHYS_DEFENCE);
        BattleAddStatMult(unitSlot, 100, 1 << STAT_MULT_MAG_DEFENCE);
        break;
    }

    if (g_BattleState.combatant[unitSlot].maxHP > g_BattleWork.party[unitSlot].capHP) {
        g_BattleState.combatant[unitSlot].maxHP = g_BattleWork.party[unitSlot].capHP;
    }
    g_BattleState.combatant[unitSlot].curHP = g_BattleState.combatant[unitSlot].maxHP;

    BattleUnitCalcSpeed(unitSlot);
    BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_MAX_HP_MP, 1);
}

static s32 BattleUnitIsNearDeath(s32 unitSlot);

static void BattleApplyStatusCountDmgBonus(void) {
    const u32 singleWeightStatuses =
        STATUS_DARKNESS | STATUS_SLOW | STATUS_SILENCE | STATUS_SADNESS | STATUS_POISON | STATUS_NEAR_DEATH;
    const u32 doubleWeightStatuses = STATUS_D_SENTENCE | STATUS_SLOW_NUMB;
    u32 attackerStatus = g_CurrentAction->attackerStatus;
    s32 bonusSteps;

    if (BattleUnitIsNearDeath(g_CurrentAction->actorSlot)) {
        attackerStatus |= STATUS_NEAR_DEATH;
    }
    bonusSteps = SysCountActiveBits(attackerStatus & singleWeightStatuses);
    bonusSteps += SysCountActiveBits(attackerStatus & doubleWeightStatuses) * 2;
    g_CurrentAction->damage *= bonusSteps + 1;
}

static void BattleApplyNearDeathDmgBonus(void) {
    s32 damageMultiplier = 1;

    if (BattleUnitIsNearDeath(g_CurrentAction->actorSlot)) {
        damageMultiplier = 2;
    }
    // At or below a quarter of max HP, Death Sentence brings the total to 8x.
    if (g_CurrentAction->attackerStatus & STATUS_D_SENTENCE) {
        damageMultiplier *= 4;
    }
    g_CurrentAction->damage *= damageMultiplier;
}

// Missing Score counts AP from materia in the weapon up to its last level
// threshold. Only complete groups of 10,000 AP count, even when basePower
// is large enough that keeping the remainder would change the result.
void BattleSetPowerFromWeaponMateriaAp(void) {
    SavePartyMember* partyMember = g_BattleWork.party[g_CurrentAction->actorSlot].partyMember;
    const s32 apPerPower = 10000;
    s32 totalAp = 0;
    s32 slot;
    s32 level;

    for (slot = 0; slot < NUM_MATERIA_ROW; slot++) {
        u32 materia = partyMember->materia_weapon[slot];
        s32 ap = MATERIA_AP(materia);

        if (materia != MATERIA_EMPTY) {
            MateriaData* materiaData = &g_MateriaData[MATERIA_ID(materia)];
            s32 masteryAp = 0;

            for (level = 0; level < LEN(materiaData->levelUpApLimits); level++) {
                if (materiaData->levelUpApLimits[level] != 0xFFFF) {
                    masteryAp = materiaData->levelUpApLimits[level] * 100;
                }
            }

            if (masteryAp < ap) {
                ap = masteryAp;
            }

            totalAp += ap;
        }
    }

#ifdef SCALED_WEAPON_POWER
    g_CurrentAction->power = totalAp / apPerPower * g_CurrentAction->basePower / NORMAL_WEAPON_POWER + 1;
#else
    g_CurrentAction->power = totalAp / apPerPower + 1;
#endif
}

static void BattleApplyKoAllyDmgBonus(void) {
    s32 damageMultiplier = 1;
    s32 partySlot;

    for (partySlot = 0; partySlot < NUM_PARTY; partySlot++) {
        if (g_BattleState.combatant[partySlot].status & STATUS_DEATH) {
            damageMultiplier += 1;
        }
    }
    g_CurrentAction->damage *= damageMultiplier;
}

static s32 BattleIsOpposingTeams(s32 firstSlot, s32 secondSlot) {
    s32 partyCount = firstSlot < START_ENEMY;

    if (secondSlot < START_ENEMY) {
        partyCount++;
    }
    return partyCount & 1;
}

static s32 BattleGetRndOpponentBit(s32 unitSlot) {
    s32 teamMask = ALLY_TEAM_MASK;
    if (unitSlot < START_ENEMY) {
        teamMask = ENEMY_TEAM_MASK;
    }
    return BattleOpcodeGetRndBit(g_BattleData.targetableMask & teamMask) & 0xFFFF;
}

// Queues a battle action from the current action state
void BattleQueueCurrentAction(s32 targetMask) {
    BattleActionQueueEntry* entry = BattleActionQueueAlloc();
    s32 i;

    g_CurrentAction->targetCount = SysCountActiveBits(targetMask);
    entry->actorSlot = g_CurrentAction->actorSlot;
    entry->type = g_CurrentAction->queueEntryType;
    entry->animId = g_CurrentAction->animId;

    // An enemy under Frog attacks with the animations of the party's commands
#ifdef PRESERVE_FROG_SELF_EFFECT
    if (g_CurrentAction->actorSlot >= START_ENEMY && (g_CurrentAction->attackerStatus & STATUS_FROG) &&
        entry->animId != ANIM_SELF_EFFECT) {
#else
    if (g_CurrentAction->actorSlot >= START_ENEMY && (g_CurrentAction->attackerStatus & STATUS_FROG)) {
#endif
        if (g_CurrentAction->cmdIndex == CMD_ENEMY_ATTACK && g_CurrentAction->attackEffectId == 0xFF) {
            entry->animId = ANIM_ATTACK;
        } else if (g_CurrentAction->cmdIndex <= CMD_ENEMY_ATTACK) {
            entry->animId = ANIM_MAGIC;
        }
    }

    // Remap animId from single to multi when hitting multiple targets
    if (g_CurrentAction->actorSlot < NUM_PARTY &&
        (g_CurrentAction->targetCount >= 2 || (g_CurrentAction->actionFlags & ACTION_MULTI_TARGET_ANIM))) {
        for (i = 0; i < NUM_MULTI_TARGET_ANIMS; i++) {
            if (entry->animId == g_BattleMultiTargetAnims[i][0]) {
                entry->animId = g_BattleMultiTargetAnims[i][1];
                break;
            }
        }
    }

    entry->cmdIndex = g_CurrentAction->cmdIndex;
    entry->attackEffectId = g_CurrentAction->attackEffectId;
    entry->cameraId =
        g_CurrentAction->targetCount >= 2 ? g_CurrentAction->cameraIdMulti : g_CurrentAction->cameraIdSingle;
    entry->param = g_CurrentAction->displayActionIndex;
    entry->reserved4 = 0;
}

// Selects a random eligible party member in the same zone to cover the targeted ally, and
// redirects the attack to them
void BattleResolveCover(BattleQueueTargetEntry* entry) {
    const s32 coverBlockStatuses =
        (STATUS_DEATH | STATUS_SLEEP | STATUS_CONFUSE | STATUS_STOP | STATUS_FROG | STATUS_SMALL | STATUS_PETRIFY |
         STATUS_BERSERK | STATUS_PARALYSIS | STATUS_DARKNESS | STATUS_IMPRISONED);
    s32 targetSlot = entry->targetSlot;
    u16 targetZone;
    s32 changedStatuses;
    s32 successfulCovers;
    s32 zone;
    s32 ally;

    // Zone masks can overlap. Use the first match.
    for (zone = 0; zone < LEN(g_BattleData.unitZoneMask); zone++) {
        targetZone = g_BattleData.unitZoneMask[zone];
        if ((targetZone >> targetSlot) & 1) {
            break;
        }
    }

    if (targetSlot >= NUM_PARTY) {
        return;
    }

    if (g_CurrentAction->power == 0) {
        return;
    }

    if (targetSlot == g_CurrentAction->actorSlot) {
        return;
    }

    if (g_CurrentAction->targetCount != 1) {
        return;
    }

    changedStatuses = g_CurrentAction->statusChanges[STATUS_INFLICT] | g_CurrentAction->statusChanges[STATUS_CURE] |
                      g_CurrentAction->statusChanges[STATUS_TOGGLE];
    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL || changedStatuses & STATUS_FROG) {
        return;
    }

    if (g_CurrentAction->cmdIndex == CMD_ENEMY_ATTACK && g_CurrentAction->attackEffectId != 0xFF) {
        return;
    }

    // Roll once per eligible ally, then pick one of the successful players.
    successfulCovers = 0;
    for (ally = 0; ally < NUM_PARTY; ally++) {
        if (!(g_BattleWork.turn[ally].miscFlags & BATTLE_MISC_TRANSFORMED) && (targetZone >> ally) & 1) {
            s32 coverChance = g_ActiveCharacters[ally].coverChance;
            if (!coverChance) {
                continue;
            }

            if (g_CurrentAction->actorSlot == ally || targetSlot == ally) {
                continue;
            }

            if (g_BattleState.combatant[ally].status & coverBlockStatuses) {
                continue;
            }

            if ((u8)SysGetRandomByteRange(100) < coverChance) {
                successfulCovers |= 1 << ally;
            }
        }
    }

    successfulCovers = SysSelectRandomBit(successfulCovers & g_BattleState.playerUnitMask);
    if (successfulCovers) {
        entry->targetSlot = SysGetHighestBitNumber(successfulCovers);
        // The animation needs the original target here to move the covering player.
        entry->sourceSlot = targetSlot;
        g_BattleState.combatant[entry->targetSlot].coverTargetId = g_BattleState.combatant[targetSlot].unitLetterIndex;
    }
}

static void BattleDropUnreachableTargets(void);
static void BattleApplyPendingAbsorb(s32 unitSlot, s32 isMp);
static void BattleMainDmgCalculation(s32 sourceSlot, s32 targetSlot);

// Action resolution
//
// A command can have several attacks in sequence (Tifa's reels, 4x-Cut).
// Each attack can take several passes (Reflect, Quadra Magic). Within a pass,
// each source has a set of targets and can roll several hits against that set.
void BattleActionExecute(void) {
    s32 i;

    g_BattlePassFlags = 0;

    if (g_CurrentAction->animId == -1) {
        return;
    }

    if (g_CurrentAction->failReasonTextId != -1) {
        BattleQueueFailedAction(g_CurrentAction->failReasonTextId);
        return;
    }

    if (g_CurrentAction->cmdIndex <= CMD_ENEMY_ATTACK && BattleCheckActionBlocked()) {
        return;
    }

    if (g_CurrentAction->materiaEffects) {
        BattleApplyMateriaEffects(g_CurrentAction->materiaEffects);
    }

    g_CurrentAction->sequenceTargetsMask = g_CurrentAction->allowedTargetsMask;
#ifdef SCALED_WEAPON_POWER
    g_CurrentAction->basePower = g_CurrentAction->power;
#endif
    g_CurrentAction->sequenceLength--;

    while (g_CurrentAction->sequenceLength != -1) {
        for (i = 0; i < LEN(g_CurrentAction->sequenceActions); i++) {
            s32 action = g_CurrentAction->sequenceActions[i];
            if (action == SEQUENCE_ACTION_EMPTY) {
                continue;
            }

            g_CurrentAction->sequenceActions[i] = SEQUENCE_ACTION_EMPTY;
            g_CurrentAction->absoluteActionIndex = action & ~SEQUENCE_ACTION_CRITICAL;
            g_CurrentAction->displayActionIndex = action & ~SEQUENCE_ACTION_CRITICAL;
            g_CurrentAction->targetFlags = TARGET_FLAGS_UNSET;

            BattleReloadAttackData();
            if (action & SEQUENCE_ACTION_CRITICAL) {
                g_CurrentAction->attackFlags &= ~ATTACK_NO_SURE_CRITICAL;
            }
            break;
        }

        g_BattleReflectedMask = 0;

        g_CurrentAction->allowedTargetsMask = g_CurrentAction->sequenceTargetsMask;
        g_CurrentAction->multiHitCount = g_CurrentAction->multiHitsLeft;

        BattleSelectTargets();
        BattleDropUnreachableTargets();

        if (g_CurrentAction->actionFlags & ACTION_SKIP_DEAD_TARGETS) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if (((g_CurrentAction->allowedTargetsMask >> i) & 1) &&
                    (g_BattleState.combatant[i].status & STATUS_DEATH)) {
                    g_CurrentAction->allowedTargetsMask = g_CurrentAction->allowedTargetsMask & ~(1 << i);
                }
            }
            if (!g_CurrentAction->allowedTargetsMask) {
                BattleQueueActorAnim(g_CurrentAction->animId);
                break;
            }
        } else if (!g_CurrentAction->allowedTargetsMask) {
            BattleQueueFailedAction(g_CurrentAction->failReasonTextId);
            break;
        }

        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleNextPassTargetMasks[i] = 0;
            g_BattleReflectTargets[i] = -1;
        }

        BattleSetFormulaAndAttackStat();

        g_BattlePassFlags |= PASS_PENDING | PASS_FIRST;
        // A reflected spell keeps the original actor but changes the source.
        // The first pass starts with only the actor's row populated.
        g_BattleNextPassTargetMasks[g_CurrentAction->actorSlot] = g_CurrentAction->allowedTargetsMask;

        while (g_BattlePassFlags & PASS_PENDING) {
            if (g_BattlePassFlags & (PASS_REFLECTED | PASS_QUADRA)) {
                g_BattlePassFlags &= ~PASS_REFLECTED;

                if (g_CurrentAction->cmdIndex != CMD_SUMMON) {
                    g_CurrentAction->queueEntryType = QUEUE_ENTRY_EFFECT_ONLY;
                }
            }

            // Take a snapshot before resolving hits. Even an earlier slot reflecting
            // onto a later slot must wait for the next pass.
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                g_BattlePassTargetMasks[i] = g_BattleNextPassTargetMasks[i];
                g_BattleNextPassTargetMasks[i] = 0;
            }

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                s32 sourceTargets = g_BattlePassTargetMasks[i];

                if (!sourceTargets) {
                    continue;
                }

                g_CurrentAction->sourceSlot = i;
                g_CurrentAction->landedHitCount = 0;
                g_CurrentAction->multiHitsLeft = g_CurrentAction->multiHitCount;

                BattleSaveActionQueuePos();
                BattleQueueCurrentAction(sourceTargets);

                // An ordinary attack uses zero as its repeat count but still runs once.
                while (1) {
                    const s32 multiTargetFlags = TARGET_TOGGLE_MULTIPLE | TARGET_MULTIPLE_DEFAULT;
                    s32 pickRandomTarget = g_CurrentAction->multiHitsLeft != 0;
                    s32 targetSlot;

                    g_CurrentAction->allowedTargetsMask = sourceTargets;
                    if (g_CurrentAction->quadraHitsLeft &&
                        (g_CurrentAction->targetFlags & multiTargetFlags) != TARGET_MULTIPLE_DEFAULT) {
                        pickRandomTarget = 1;
                    }

                    if (g_CurrentAction->targetFlags & TARGET_RANDOM) {
                        pickRandomTarget = 1;
                    }

                    if (g_CurrentAction->cmdIndex == CMD_SUMMON) {
                        pickRandomTarget = 0;
                    }

                    if (pickRandomTarget) {
                        g_CurrentAction->allowedTargetsMask = SysSelectRandomBit(g_CurrentAction->allowedTargetsMask);
                    }

                    for (targetSlot = 0; targetSlot < NUM_BATTLE_ACTOR; targetSlot++) {
                        if ((g_CurrentAction->allowedTargetsMask >> targetSlot) & 1) {
                            BattleMainDmgCalculation(i, targetSlot);
                        }
                    }

                    if (g_CurrentAction->multiHitsLeft == 0 || --g_CurrentAction->multiHitsLeft == 0) {
                        break;
                    }
                }

                BattleEndQueueTargets();
                BattleApplyActionEffect(EFFECT_PHASE_ACTION_END);
            }

            // Drain is paid to each source after every hit in the pass has resolved.
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if (g_BattleWork.turn[i].pendingHpAbsorb) {
                    BattleApplyPendingAbsorb(i, 0);
                }

                if (g_BattleWork.turn[i].pendingMpAbsorb) {
                    BattleApplyPendingAbsorb(i, 1);
                }
            }

            // Process reflected hits before spending another Quadra Magic cast.
            if (!(g_BattlePassFlags & PASS_REFLECTED)) {
                if (g_CurrentAction->quadraHitsLeft) {
                    g_CurrentAction->quadraHitsLeft--;
                }

                if (g_CurrentAction->quadraHitsLeft) {
                    // Only the original JP release goes back to the full sequence
                    // target mask. Other versions keep the last hit's selection.
#ifdef QUADRA_RESELECT_FROM_SEQUENCE
                    s32 nextCastTargets = g_CurrentAction->sequenceTargetsMask;
#else
                    s32 nextCastTargets = g_CurrentAction->allowedTargetsMask;
#endif
                    if (g_CurrentAction->cmdIndex == CMD_SUMMON) {
                        nextCastTargets = g_BattleData.targetableMask & ENEMY_TEAM_MASK;
                    }

                    if (nextCastTargets) {
                        s32 targetSlot;
                        for (targetSlot = 0; targetSlot < NUM_BATTLE_ACTOR; targetSlot++) {
                            if (g_BattleState.combatant[targetSlot].status & STATUS_DEATH) {
                                nextCastTargets &= ~(1 << targetSlot);
                            }
                        }

                        g_BattleNextPassTargetMasks[g_CurrentAction->actorSlot] = nextCastTargets;
                        if (!nextCastTargets) {
                            g_CurrentAction->quadraHitsLeft = 0;
                        }
                    }
                }
                if (g_CurrentAction->quadraHitsLeft) {
                    g_BattlePassFlags |= PASS_QUADRA;
                } else {
                    g_BattlePassFlags &= ~PASS_PENDING;
                }
            }

            if (g_CurrentAction->actionFlags & ACTION_KEEP_CAMERA) {
                g_CurrentAction->cameraIdSingle = CAM_SCRIPT_KEEP;
            } else {
                g_CurrentAction->cameraIdSingle = CAM_SCRIPT_IDLE;
            }
            g_CurrentAction->cameraIdMulti = g_CurrentAction->cameraIdSingle;
        }

        if (g_CurrentAction->animId == ANIM_4X_CUT) {
            g_CurrentAction->animId = ANIM_4X_CUT_2;
        } else if (g_CurrentAction->animId == ANIM_4X_CUT_2) {
            g_CurrentAction->animId = ANIM_4X_CUT_3;
        } else if (g_CurrentAction->animId == ANIM_4X_CUT_3) {
            g_CurrentAction->animId = ANIM_4X_CUT_4;
        } else if (g_CurrentAction->animId == ANIM_2X_CUT) {
            g_CurrentAction->animId = ANIM_2X_CUT_2;
            g_CurrentAction->sequenceTargetsMask = g_CurrentAction->allowedTargetsMask;
        }

        g_CurrentAction->sequenceLength--;
    }

    if (g_CurrentAction->actionFlags & ACTION_END_POSE) {
        BattleQueueActorAnim(ANIM_END_SEQUENCE);
    }

    if (g_CurrentAction->endTextId != -1) {
        BattleQueueMessage(g_CurrentAction->endTextId);
    }
}

// Affinities and the results of one hit

void BattleResolveAffinityPreDamage(void) {
    s32 curedStatuses;

    // Absorb reverses status changes too. Revive becomes instant death,
    // and an attack that inflicts Death becomes a full cure.
    if (g_CurrentAction->affinityFlags & AFFINITY_ABSORB) {
        curedStatuses = g_CurrentAction->targetStatusChanges[STATUS_CURE];
        g_CurrentAction->targetStatusChanges[STATUS_CURE] = g_CurrentAction->targetStatusChanges[STATUS_INFLICT];
        g_CurrentAction->targetStatusChanges[STATUS_INFLICT] = curedStatuses;

        if (curedStatuses & STATUS_DEATH) {
            g_CurrentAction->targetStatusChanges[STATUS_INFLICT] = curedStatuses & ~STATUS_DEATH;
            g_CurrentAction->affinityFlags = AFFINITY_DEATH;
        }
        if (g_CurrentAction->targetStatusChanges[STATUS_CURE] & STATUS_DEATH) {
            g_CurrentAction->targetStatusChanges[STATUS_CURE] &= ~STATUS_DEATH;
            g_CurrentAction->affinityFlags = AFFINITY_FULL_CURE;
        }
    }

    if (g_CurrentAction->affinityFlags & AFFINITY_DEATH) {
        switch (g_CurrentAction->dmgFormulaId) {
        case DMG_FORMULA_CURRENT_PERCENT:
        case DMG_FORMULA_MAX_PERCENT:
            if ((u8)SysGetRandomByteRange(32) >= g_CurrentAction->power) {
                g_CurrentAction->affinityFlags = (g_CurrentAction->affinityFlags & ~AFFINITY_DEATH) | AFFINITY_NULLIFY;
            }
            break;
        }
    }

    // A status-only attack scales its success rate instead of a damage amount.
    if (g_CurrentAction->power == 0) {
        if (g_CurrentAction->affinityFlags & AFFINITY_DOUBLE) {
            g_CurrentAction->targetAttackPercent *= 2;
        }
        if (g_CurrentAction->affinityFlags & AFFINITY_HALF) {
            g_CurrentAction->targetAttackPercent >>= 1;
        }
    }
}

void BattleResolveAffinityPostDamage(void) {
    if (g_CurrentAction->affinityFlags & AFFINITY_ABSORB) {
        g_CurrentAction->damageFlags ^= DAMAGE_HEAL;
    } else {
        if (g_CurrentAction->affinityFlags & AFFINITY_DOUBLE) {
            g_CurrentAction->damage *= 2;
        }
        if (g_CurrentAction->affinityFlags & AFFINITY_HALF) {
            // Half damage rounds up, including a one-point hit.
            g_CurrentAction->damage++;
            g_CurrentAction->damage >>= 1;
        }
    }

    if (g_CurrentAction->affinityFlags & AFFINITY_DEATH) {
        if (g_CurrentAction->targetStatus & STATUS_DEATH) {
            g_CurrentAction->hitFlags |= ACTION_MISS | ACTION_NO_DAMAGE;
            BattleClearHitResult();
        } else {
            g_CurrentAction->displayDamage = DAMAGE_TEXT_DEATH;
            g_CurrentAction->targetStatusChanges[STATUS_INFLICT] |= STATUS_DEATH;
            g_CurrentAction->targetStatusChanges[STATUS_CURE] &= ~STATUS_DEATH;
            g_CurrentAction->hitFlags &= ~ACTION_NO_DAMAGE;
            g_CurrentAction->damageFlags &= ~DAMAGE_HEAL;
        }
    } else if (g_CurrentAction->affinityFlags & AFFINITY_FULL_CURE) {
        g_BattleState.combatant[g_CurrentAction->targetSlot].curHP =
            g_BattleState.combatant[g_CurrentAction->targetSlot].maxHP;
        g_BattleState.combatant[g_CurrentAction->targetSlot].curMP =
            g_BattleState.combatant[g_CurrentAction->targetSlot].maxMP;

        g_CurrentAction->damageFlags = DAMAGE_HEAL;
        g_CurrentAction->displayDamage = DAMAGE_TEXT_RECOVERY;
        g_CurrentAction->hitFlags &= ~ACTION_NO_DAMAGE;
        g_CurrentAction->targetStatusChanges[STATUS_INFLICT] &= ~STATUS_DEATH;
    } else if (g_CurrentAction->affinityFlags & AFFINITY_NULLIFY) {
        if ((g_CurrentAction->targetStatusChangeMask != 0) || (g_CurrentAction->elements & ELEMENT_EARTH)) {
            g_CurrentAction->hitFlags |= ACTION_MISS;
        }
        BattleClearHitResult();
    }
}

#define DISTANT_ROW 16 // enemies from this row on are out of reach for melee attacks

static void BattleDropUnreachableTargets(void) {
    s32 mask;
    s32 i;

    if (!(g_CurrentAction->actionFlags & ACTION_LONG_REACH) && g_CurrentAction->actorSlot < NUM_PARTY &&
        ((g_CurrentAction->elements & ELEMENTS_MELEE) || g_CurrentAction->cmdIndex == CMD_STEAL)) {
        mask = g_CurrentAction->allowedTargetsMask;
        for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
            if (g_BattleState.combatant[i].formationRow >= DISTANT_ROW) {
                mask &= ~(1 << i);
            }
        }
        if (mask != g_CurrentAction->allowedTargetsMask) {
            if (g_ActiveCharacters[g_CurrentAction->actorSlot].characterFlags & CHARFLAG_LONG_RANGE) {
                g_CurrentAction->actionFlags |= ACTION_MULTI_TARGET_ANIM;
            } else {
                g_CurrentAction->allowedTargetsMask = mask;
                if (mask == 0) {
                    g_CurrentAction->failReasonTextId = BATTLE_TEXT_CANNOT_REACH;
                }
            }
        }
    }
}

static void BattleLearnEnemySkill(void) {
    u16 id;
    s32 bit = 1 << (g_CurrentAction->absoluteActionIndex - ENEMY_SKILL_START);

    if (!(g_BattleData.flags & EVENT_BATTLE_SQUARE)) {
        if (!(g_CurrentAction->partyWork->enemySkillMateriaData & bit)) {
            g_CurrentAction->partyWork->enemySkillMateriaData |= bit;
            id = g_CurrentAction->absoluteActionIndex;
            BattleAddStringToDisplay(g_CurrentAction->targetSlot, BATTLE_TEXT_LEARNED_ENEMY_SKILL, 1, &id);
            BattleQueueEvent(EVENT_QUEUE_MAIN, g_CurrentAction->targetSlot, MAIN_EVENT_ENEMY_SKILL, id);
            g_CurrentAction->hurtAnimId = ANIM_REFLECT;
        }
    }
}

static s32 BattleIsDamageNullified(s32 unitSlot);
static void BattleQueueUnassignedResultDisplay(BattleQueueTargetEntry* entry);
static void BattleApplyDefaultAbsorbEffect(void);
static s32 BattleApplyStatMult(s32 unitSlot, s32 value, s32 statIndex);

void BattleResolvePendingAbsorb(s32 targetSlot, s32 isMp) {
    BattleQueueTargetEntry* entry;
    s32 damage;
    u16 flags = TARGET_ENTRY_HIT;

    if (isMp != 0) {
        damage = g_BattleWork.turn[targetSlot].pendingMpAbsorb;
        g_BattleWork.turn[targetSlot].pendingMpAbsorb = 0;
    } else {
        damage = g_BattleWork.turn[targetSlot].pendingHpAbsorb;
        g_BattleWork.turn[targetSlot].pendingHpAbsorb = 0;
    }

    g_CurrentAction->targetSlot = targetSlot;
    g_CurrentAction->damageFlags = isMp != 0 ? DAMAGE_MP : 0;

    if (damage < 0) {
        damage = -damage;
        g_CurrentAction->damageFlags |= DAMAGE_HEAL;
    }

    if (BattleIsDamageNullified(targetSlot) != 0) {
        damage = 0;
    }

    g_CurrentAction->damage = damage;
    BattleApplyDamageAndChargeLimitGauge();

    if (g_BattleState.combatant[targetSlot].status & STATUS_DEATH) {
        flags |= TARGET_ENTRY_KILL;
        g_CurrentAction->killedMask |= 1 << targetSlot;
    }

    entry = BattleQueueTargetAlloc();
    entry->targetSlot = targetSlot;
    entry->sourceSlot = targetSlot;
    entry->hurtAnimId = ANIM_ABSORB;
    entry->flags = flags;
    entry->targetStatus = g_BattleState.combatant[targetSlot].status;
    BattleCreateImpactData(entry, g_CurrentAction->damage, g_CurrentAction->damageFlags, -1, -1);
}

static void BattleApplyPendingAbsorb(s32 unitSlot, s32 isMp) {
    BattleActionQueueEntry* entry;

    if (!(g_BattleState.combatant[unitSlot].status & STATUS_DEATH)) {
        entry = BattleActionQueueAlloc();
        entry->type = QUEUE_ENTRY_ACTION;
        entry->animId = ANIM_ABSORB;
        entry->actorSlot = unitSlot;
        entry->cmdIndex = 0;
        entry->attackEffectId = 0;
        entry->cameraId = CAM_SCRIPT_IDLE;
        entry->param = 0;
        entry->reserved4 = 0;
        BattleResolvePendingAbsorb(unitSlot, isMp);
        BattleEndQueueTargets();
    }
}

void BattleCreateImpactData(BattleQueueTargetEntry* entry, s16 damage, u16 damageFlags, s16 impactSfxId,
                            s16 impactEffectId) {
    s32 targetSlot = entry->targetSlot;

    BattleImpactData* impactData = BattleAllocImpactData(entry);
    impactData->damage = damage;
    impactData->damageFlags = damageFlags;
    impactData->impactSfxId = impactSfxId;
    impactData->impactEffectId = impactEffectId;
    impactData->currentHp = g_BattleState.combatant[targetSlot].curHP;
    impactData->currentMp = g_BattleState.combatant[targetSlot].curMP;
}

enum { STATUS_PAIR_SPEED, STATUS_PAIR_MOOD, NUM_STATUS_PAIRS };
enum { IMPACT_NORMAL, IMPACT_CRITICAL, IMPACT_MISS };
#define STEAL_HITS_REMAINING 8

const s32 g_BattleOpposedStatuses[NUM_STATUS_PAIRS][2] = {
    {STATUS_SLOW, STATUS_HASTE},
    {STATUS_SADNESS, STATUS_FURY},
};

// Kinds of BattleAddPendingAbsorb
#define ABSORB_MP 1
#define ABSORB_HP 2

// Resolve one source/target pair. Cover can replace the target before the
// formula runs. Reflect instead queues another source for the next pass.
static void BattleMainDmgCalculation(s32 sourceSlot, s32 targetSlot) {
    BattleQueueTargetEntry* target;
    s32 damageCap;
    s32 mpCap;
    s32 oldStatus;
    s32 newStatus;
    s32 changeableStatuses;
    s32 hitFlags;
    s32 reflectedTarget;
    s32 pair;
    s32 side;
    s32 isReflected;
    BattleTurnWork* reflector;

    target = BattleQueueTargetAlloc();
    target->targetSlot = targetSlot;
    target->sourceSlot = sourceSlot;
    target->flags = 0;
    g_BattleState.combatant[targetSlot].coverTargetId = 0xFF;
    BattleResolveCover(target);
    BattleCalcTargStats(target->targetSlot);
    if (target->targetSlot != targetSlot) {
        // someone covered the target
        BattleClearLastEntryCamera();
        g_CurrentAction->hitFlags |= ACTION_COVERED;
    }

    targetSlot = g_CurrentAction->targetSlot;
    BattleCalcAffinityFlags();
    BattleResolveAffinityPreDamage();
    if (g_CurrentAction->elements & ELEMENT_RESTORATIVE) {
        g_CurrentAction->damageFlags |= DAMAGE_HEAL;
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP)) {
        g_CurrentAction->damageFlags |= DAMAGE_MP;
    }
    if (g_BattleState.combatant[targetSlot].stateFlags & UNIT_AUTO_EVADE) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }
    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        BattleDmgFormulaRun();
    }
    BattleApplyActionEffect(EFFECT_PHASE_AFTER_DAMAGE);
    if (g_CurrentAction->power == 0) {
        g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
    }
    if (BattleUnitIsImmuneToAttack(targetSlot) != 0) {
        g_CurrentAction->affinityFlags = AFFINITY_NULLIFY;
    }

    isReflected = 0;
    BattleResolveAffinityPostDamage();
    if (!(g_CurrentAction->attackFlags & ATTACK_NO_REFLECT) && !((g_BattleReflectedMask >> targetSlot) & 1)) {
        isReflected = (g_CurrentAction->targetStatus >> 18) & 1; // STATUS_REFLECT
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_HITS_LIVING) && !isReflected &&
        !(g_CurrentAction->targetStatus & STATUS_DEATH) &&
        !(g_CurrentAction->affinityFlags & (AFFINITY_DEATH | AFFINITY_ABSORB | AFFINITY_FULL_CURE))) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }

    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        g_CurrentAction->landedHitCount++;
        target->flags |= TARGET_ENTRY_HIT;
        BattleApplyActionEffect(EFFECT_PHASE_LANDED_HIT);
        if (g_CurrentAction->actorSlot != targetSlot) {
            g_CurrentAction->hitMask |= 1 << targetSlot;
        }
#ifdef STEAL_ON_EVERY_HIT
        if (g_CurrentAction->hitFlags & ACTION_STEAL) {
#else
        if ((g_CurrentAction->hitFlags & ACTION_STEAL) && (g_CurrentAction->multiHitsLeft <= STEAL_HITS_REMAINING)) {
#endif
            BattleAttemptStealFromEnemy();
        }
        if (isReflected) {
            // Return an enemy spell to its source. For friendly fire, reuse the first opponent
            // rolled for this reflector until the next attack in the sequence.
            if (BattleIsOpposingTeams(sourceSlot, targetSlot) != 0) {
                reflectedTarget = sourceSlot;
            } else {
                if (g_BattleReflectTargets[targetSlot] == -1) {
                    g_BattleReflectTargets[targetSlot] = SysGetHighestBitNumber(BattleGetRndOpponentBit(targetSlot));
                }
                reflectedTarget = g_BattleReflectTargets[targetSlot];
            }
            g_BattlePassFlags |= PASS_REFLECTED;
            g_BattleNextPassTargetMasks[targetSlot] |= 1 << reflectedTarget;
            BattleClearHitResult();
            reflector = g_CurrentAction->turnWork;
            // Permanent Reflect works once per attack. A temporary charge at zero
            // still bounces this hit, then queues removal of the status.
            if (reflector->statusProtectionMask & STATUS_REFLECT) {
                g_BattleReflectedMask |= 1 << targetSlot;
            } else if (reflector->reflectsLeft != 0) {
                reflector->reflectsLeft--;
            } else {
                g_CurrentAction->targetStatusChanges[STATUS_CURE] |= STATUS_REFLECT;
            }
            g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE;
            target->flags |= TARGET_ENTRY_REFLECT;
            if (targetSlot < NUM_PARTY) {
                g_CurrentAction->hurtAnimId = ANIM_REFLECT;
            }
        }
        if (g_CurrentAction->hitFlags & ACTION_BARRIER) {
            target->flags |= TARGET_ENTRY_BARRIER;
        }
        if (g_CurrentAction->hitFlags & ACTION_M_BARRIER) {
            target->flags |= TARGET_ENTRY_M_BARRIER;
        }
    } else {
        BattleClearHitResult();
    }

    if (targetSlot < NUM_PARTY) {
        damageCap = g_BattleWork.party[targetSlot].capHP;
        mpCap = g_BattleWork.party[targetSlot].capMP;
    } else {
        damageCap = MAX_HP;
        mpCap = MAX_MP;
    }
    if (g_CurrentAction->damageFlags & DAMAGE_MP) {
        damageCap = mpCap;
    }
    if (damageCap < g_CurrentAction->damage) {
        g_CurrentAction->damage = damageCap;
    }
    if (BattleIsDamageNullified(targetSlot) != 0) {
        g_CurrentAction->damage = 0;
    }
    if (g_CurrentAction->damage != 0) {
        // All Lucky 7s uses the actor's HP before the action, even on a reflected hit.
        damageCap = g_BattleWork.turn[g_CurrentAction->actorSlot].prevHP;
        if (damageCap == LUCKY_7777) {
            g_CurrentAction->damage = damageCap;
        }
    }

    // What to show for this hit
    hitFlags = g_CurrentAction->hitFlags;
    if (!(hitFlags & (ACTION_MISS | ACTION_NO_DAMAGE))) {
        if (!(g_CurrentAction->damageFlags & DAMAGE_HEAL) && (g_CurrentAction->actorSlot != targetSlot)) {
            g_CurrentAction->provokedMask |= 1 << targetSlot;
        }
        if (g_CurrentAction->displayDamage == DAMAGE_TEXT_MISS) {
            g_CurrentAction->displayDamage = g_CurrentAction->damage;
        }
        g_CurrentAction->targetImpactEffectId = g_CurrentAction->impactEffectId;
        if (g_CurrentAction->damageFlags & DAMAGE_CRITICAL) {
            g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[IMPACT_CRITICAL];
        } else {
            g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[IMPACT_NORMAL];
        }
        if ((g_CurrentAction->damageFlags & DAMAGE_HEAL) || (g_CurrentAction->displayDamage == 0)) {
            g_CurrentAction->hurtAnimId = ANIM_NO_REACTION;
        } else {
            BattleSelectHurtAnim(0);
        }
    } else if (hitFlags & ACTION_MISS) {
        g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[IMPACT_MISS];
    } else {
        g_CurrentAction->targetImpactSfxId = g_CurrentAction->impactSfxIds[IMPACT_NORMAL];
        if (g_CurrentAction->affinityFlags & AFFINITY_DEATH) {
            BattleSelectHurtAnim(0);
        }
    }

    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        // Change the statuses that the target isn't protected against. Slow and Haste replace each
        // other, Sadness and Fury cancel each other
        changeableStatuses = ~g_CurrentAction->targetProtectionStatus;
        oldStatus = g_CurrentAction->targetStatus;
        newStatus = oldStatus;
        for (pair = 0; pair < LEN(g_BattleOpposedStatuses); pair++) {
            for (side = 0; side < LEN(g_BattleOpposedStatuses[pair]); side++) {
                if (g_CurrentAction->targetStatusChanges[STATUS_INFLICT] & g_BattleOpposedStatuses[pair][side]) {
                    if ((pair == STATUS_PAIR_MOOD) &&
                        (newStatus & g_BattleOpposedStatuses[STATUS_PAIR_MOOD][side ^ 1])) {
                        g_CurrentAction->targetStatusChanges[STATUS_INFLICT] &=
                            ~g_BattleOpposedStatuses[STATUS_PAIR_MOOD][side];
                    }
                    g_CurrentAction->targetStatusChanges[STATUS_CURE] |= g_BattleOpposedStatuses[pair][side ^ 1];
                }
            }
        }
        if (g_CurrentAction->displayDamage == DAMAGE_TEXT_DEATH) {
            changeableStatuses |= STATUS_DEATH;
        }
        // Apply in order. A cure wins over a simultaneous infliction, then toggles run last.
        newStatus |= g_CurrentAction->targetStatusChanges[STATUS_INFLICT] & changeableStatuses;
        newStatus &= ~(g_CurrentAction->targetStatusChanges[STATUS_CURE] & changeableStatuses);
        newStatus ^= g_CurrentAction->targetStatusChanges[STATUS_TOGGLE] & changeableStatuses;
        g_CurrentAction->targetStatus = newStatus;
        g_BattleState.combatant[targetSlot].status = newStatus;
        if (oldStatus != newStatus) {
            if (newStatus & g_CurrentAction->targetStatusChangeMask) {
                if (g_CurrentAction->actorSlot != targetSlot) {
                    g_CurrentAction->provokedMask |= 1 << targetSlot;
                }
            }
            if ((oldStatus ^ newStatus) & STATUS_DEATH) {
                BattleSelectHurtAnim(oldStatus & STATUS_DEATH);
            } else {
                target->flags |= TARGET_ENTRY_STATUS;
            }
        } else {
            g_CurrentAction->hitFlags |= ACTION_STATUS_UNCHANGED;
        }
    } else {
        g_CurrentAction->hitFlags |= ACTION_STATUS_UNCHANGED;
    }

    BattleApplyDamageAndChargeLimitGauge();
    if ((g_CurrentAction->hitFlags & (ACTION_MISS | ACTION_SHOW_MISS)) == (ACTION_MISS | ACTION_SHOW_MISS)) {
        g_CurrentAction->hitFlags &= ~ACTION_NO_DAMAGE;
    }
    if (!(g_CurrentAction->hitFlags & ACTION_NO_DAMAGE)) {
        BattleCreateImpactData(target, g_CurrentAction->displayDamage, g_CurrentAction->damageFlags,
                               g_CurrentAction->targetImpactSfxId, g_CurrentAction->targetImpactEffectId);
    } else if (g_CurrentAction->hitFlags & ACTION_STATUS_UNCHANGED) {
        BattleQueueUnassignedResultDisplay(target);
    }
    if (!(g_CurrentAction->attackFlags & ATTACK_NO_DRAIN)) {
        BattleApplyDefaultAbsorbEffect();
    }
    if (g_CurrentAction->actionFlags & ACTION_MP_ABSORB) {
        BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot, g_CurrentAction->damage / 100,
                               ABSORB_MP);
    }
    if (g_CurrentAction->actionFlags & ACTION_HP_ABSORB) {
        BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot, g_CurrentAction->damage / 10,
                               ABSORB_HP);
    }
    if (targetSlot < NUM_PARTY && g_CurrentAction->actorSlot >= START_ENEMY) {
        if (g_CurrentAction->partyWork->enemySkillMateriaData && (g_CurrentAction->cmdIndex == CMD_ENEMY_SKILL)) {
            BattleLearnEnemySkill();
        }
    }

    target->targetStatus = g_BattleState.combatant[targetSlot].status;
    target->hurtAnimId = g_CurrentAction->hurtAnimId;
    if (g_CurrentAction->hitFlags & ACTION_COVERED) {
        target->hurtAnimId = ANIM_COVER;
    }
    if (g_BattleState.combatant[targetSlot].status & STATUS_DEATH) {
        target->flags = (target->flags | TARGET_ENTRY_KILL) & ~TARGET_ENTRY_STATUS;
        g_CurrentAction->killedMask |= 1 << targetSlot;
        if (g_CurrentAction->cmdIndex == CMD_FLASH) {
            if (g_BattleData.actors[targetSlot].deathType < DEATH_BOSS) {
                g_BattleData.actors[targetSlot].deathType = DEATH_RISE;
            }
            BattleCreateImpactData(target, DAMAGE_TEXT_DEATH, 0, g_CurrentAction->targetImpactSfxId,
                                   g_CurrentAction->impactEffectId);
        }
    }
}

void BattleSelectHurtAnim(s32 isRevived) {
    if (isRevived) {
        if (g_CurrentAction->targetSlot >= START_ENEMY) {
            g_CurrentAction->hurtAnimId = ANIM_APPEAR;
        }
    } else {
        if (g_CurrentAction->targetStatus & STATUS_STOP) {
            g_CurrentAction->hurtAnimId = ANIM_HURT_TURN;
        } else if (g_CurrentAction->targetStatus & STATUS_FROG) {
            g_CurrentAction->hurtAnimId = ANIM_HURT_FROG;
        } else {
            g_CurrentAction->hurtAnimId = BattleGetHurtAnimScript();
        }
    }
}

void BattleCalcTargStats(s32 targetSlot) {
    s32 i;

    g_CurrentAction->targetSlot = targetSlot;
    g_CurrentAction->targetEnemyTypeIndex = -1;
    g_CurrentAction->reserved = 0;
    g_CurrentAction->damageFlags = 0;
    g_CurrentAction->targetDefense = 0;
    g_CurrentAction->damage = 0;
    g_CurrentAction->facingFlags = 0;
    g_CurrentAction->hitFlags = g_CurrentAction->actionFlags;
    g_CurrentAction->targetAttackPercent = g_CurrentAction->attackPercent;
    g_CurrentAction->hurtAnimId = g_BattleState.combatant[targetSlot].evadeActionId;
    g_CurrentAction->targetStatus = g_BattleState.combatant[targetSlot].status;
    g_CurrentAction->targetLevel = g_BattleState.combatant[targetSlot].level;
    g_CurrentAction->targetHP = g_BattleState.combatant[targetSlot].curHP;
    g_CurrentAction->targetMP = g_BattleState.combatant[targetSlot].curMP;
    g_CurrentAction->turnWork = &g_BattleWork.turn[targetSlot];

    if (targetSlot < NUM_PARTY) {
        g_CurrentAction->partyWork = &g_BattleWork.party[targetSlot];
    } else {
        g_CurrentAction->partyWork = (BattlePartyWork*)-1;
    }

    g_CurrentAction->targetImpactSfxId = -1;
    g_CurrentAction->targetImpactEffectId = -1;
    g_CurrentAction->displayDamage = DAMAGE_TEXT_MISS;

    BattleClearHitResult();

    if (g_CurrentAction->power == 0) {
        g_CurrentAction->hurtAnimId = ANIM_NO_REACTION;
    }

    if (BattleRollStatusHit()) {
        g_CurrentAction->targetStatusChangeMask = 0;
        for (i = 0; i < LEN(g_CurrentAction->statusChanges); i++) {
            g_CurrentAction->targetStatusChanges[i] = g_CurrentAction->statusChanges[i];
            if (i == STATUS_INFLICT && (g_CurrentAction->targetStatus & STATUS_PETRIFY)) {
                g_CurrentAction->targetStatusChanges[i] = 0;
            }
            g_CurrentAction->targetStatusChangeMask |= g_CurrentAction->targetStatusChanges[i];
        }
    } else if (g_CurrentAction->power == 0) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }

    g_CurrentAction->targetProtectionStatus = BattleGetStatusProtectionMask(
        g_CurrentAction->targetSlot, 1, g_CurrentAction->targetStatusChanges[STATUS_CURE] & STATUS_DEATH);
    if (g_CurrentAction->attackFlags & ATTACK_USE_DEFENCE) {
        if (!(g_CurrentAction->attackFlags & ATTACK_MAGICAL)) {
            g_CurrentAction->targetDefense = BattleApplyStatMult(
                targetSlot, g_BattleState.combatant[targetSlot].physDefence, STAT_MULT_PHYS_DEFENCE);
        } else {
            g_CurrentAction->targetDefense =
                BattleApplyStatMult(targetSlot, g_BattleState.combatant[targetSlot].magDefence, STAT_MULT_MAG_DEFENCE);
        }
    }

    if (g_CurrentAction->targetDefense > MAX_DEFENCE) {
        g_CurrentAction->targetDefense = MAX_DEFENCE;
    }

    if (targetSlot >= START_ENEMY) {
        g_CurrentAction->targetEnemyTypeIndex =
            g_BattleData.activeEncounter.formation[targetSlot - START_ENEMY].enemyTypeIndex;
    }
}

void BattleClearHitResult(void) {
    g_CurrentAction->targetStatusChanges[STATUS_INFLICT] = 0;
    g_CurrentAction->targetStatusChanges[STATUS_CURE] = 0;
    g_CurrentAction->targetStatusChanges[STATUS_TOGGLE] = 0;
    g_CurrentAction->targetStatusChangeMask = 0;
    g_CurrentAction->affinityFlags = 0;
    g_CurrentAction->damage = 0;
}

void BattleQueueFailedAction(s32 textId) {
#ifdef NAME_ENEMY_IN_FAILURE_MESSAGE
    u16 msgArgs[2];
    s32 animId = ANIM_STEP_FORWARD;
    u8 letterIndex; // of the letter behind an enemy's name
#else
    s32 animId = ANIM_STEP_FORWARD;
#endif

    // The magic commands and Limits have their own animation; the others step forward and back
    switch (g_CurrentAction->cmdIndex) {
    case CMD_MAGIC:
        animId = ANIM_CAST_MAGIC;
        break;
    case CMD_SUMMON:
        animId = ANIM_CAST_SUMMON;
        break;
    case CMD_ENEMY_SKILL:
        animId = ANIM_CAST_ENEMY_SKILL;
        break;
    case CMD_LIMIT:
        animId = ANIM_EFFECT_WAIT;
        break;
    }

    if (g_CurrentAction->actorSlot < NUM_PARTY) {
        BattleQueueActorAnim(animId);
        if (textId != -1) {
            BattleQueueMessage(textId);
            BattleQueueActorAnim(ANIM_IDLE);
        }
        if (animId == ANIM_STEP_FORWARD) {
            BattleQueueActorAnim(ANIM_STEP_BACK);
        }
    } else if (textId != -1) {
#ifdef NAME_ENEMY_IN_FAILURE_MESSAGE
        msgArgs[0] = g_CurrentAction->actorSlot;
        msgArgs[1] = -1;
        letterIndex = g_BattleWork.turn[g_CurrentAction->actorSlot].nameLetterIndex;
        if (letterIndex != 0xFF) {
            msgArgs[1] = letterIndex;
        }
        BattleAddStringToDisplay(g_CurrentAction->actorSlot, textId, 1, msgArgs);
#else
        BattleQueueMessage(textId);
#endif
    }
}

// Check the status snapshot, then charge live MP once. A skipped check
// also waives payment. Every path clears the cost, including failures.
s32 BattleCheckActionBlocked(void) {
    s32 statusBlocksCast;
    s32 failed;
    s32 failureText;

    failed = 0;
    if (!(g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags & UNIT_SKIP_ACTION_CHECKS) &&
        (g_CurrentAction->animId != ANIM_SELF_EFFECT)) {
        statusBlocksCast = 0;

        if (g_CurrentAction->attackerStatus & STATUS_SILENCE) {
            switch (g_CurrentAction->cmdIndex) {
            case CMD_MAGIC:
            case CMD_SUMMON:
            case CMD_ENEMY_SKILL:
            case CMD_W_MAGIC:
            case CMD_W_SUMMON:
                statusBlocksCast = 1;
                break;
            case CMD_ENEMY_ATTACK:
                if (g_CurrentAction->mpCost != 0) {
                    statusBlocksCast = 1;
                }
                break;
            }
        }

        if (g_CurrentAction->attackerStatus & STATUS_FROG) {
            switch (g_CurrentAction->cmdIndex) {
            case CMD_ATTACK:
            case CMD_ITEM:
                break;
            case CMD_MAGIC:
            case CMD_W_MAGIC:
                // Toad can still be cast while a frog
                if (g_CurrentAction->absoluteActionIndex != ATTACK_ID_TOAD) {
                    statusBlocksCast = 1;
                }
                break;
            case CMD_ENEMY_ATTACK:
                if (g_CurrentAction->mpCost != 0) {
                    statusBlocksCast = 1;
                }
                break;
            default:
                statusBlocksCast = 1;
                break;
            }
        }

        failureText = -1;
        if (statusBlocksCast == 0) {
            if (g_BattleState.combatant[g_CurrentAction->actorSlot].curMP >= g_CurrentAction->mpCost) {
                g_BattleState.combatant[g_CurrentAction->actorSlot].curMP -= g_CurrentAction->mpCost;
            } else {
                failureText = (g_CurrentAction->actorSlot < NUM_PARTY) ? BATTLE_TEXT_NOT_ENOUGH_MP
                                                                       : BATTLE_TEXT_SKILL_POWER_USED_UP;
                BattleQueueFailedAction(failureText);
                failed = 1;
            }
        } else {
            BattleQueueFailedAction(failureText);
            failed = 1;
        }
    }
    g_CurrentAction->mpCost = 0;
    return failed;
}

s32 BattleUnitIsImmuneToAttack(s32 unitSlot) {
    s32 result;
    s32 flags;

    result = 0;
    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL) {
        flags = g_BattleState.combatant[unitSlot].stateFlags & UNIT_IMMUNE_MAGICAL;
        result = flags != 0;
    } else if (g_BattleState.combatant[unitSlot].stateFlags & UNIT_IMMUNE_PHYSICAL) {
        result = 1;
    }

    return result;
}

static s32 BattleIsDamageNullified(s32 unitSlot) {
    return BattleUnitIsImmuneToAttack(unitSlot) != 0 ||
           (g_BattleState.combatant[unitSlot].status & (STATUS_PEERLESS | STATUS_PETRIFY)) != 0;
}

#define STATUS_CHANCE_CERTAIN 252 // the highest chance attack data can give (63 * 4); no roll from here on

// Decides whether the current action's status changes land on the current target.
// Returns 1 if they do, 0 otherwise. Some cases skip the roll entirely.
// Bug: the roll of 1 to 100 has to be below the chance, so a chance of 100 can still fail.
s32 BattleRollStatusHit(void) {
    s32 chance;
    s32 levelDiff;
    s32 statDiff;
    s32 mask;
    s32 result;

    chance = g_CurrentAction->statusChangeChance;

    // The differences end up unused
    levelDiff = g_CurrentAction->characterLevel - g_CurrentAction->targetLevel;
    statDiff = g_BattleState.combatant[g_CurrentAction->actorSlot].magAttack -
               g_BattleState.combatant[g_CurrentAction->targetSlot].magDefence;

    mask = g_CurrentAction->statusChanges[STATUS_INFLICT] | g_CurrentAction->statusChanges[STATUS_CURE] |
           g_CurrentAction->statusChanges[STATUS_TOGGLE];
    result = 1;

    if (g_CurrentAction->characterLevel < g_CurrentAction->targetLevel) {
        levelDiff *= 2;
        statDiff /= 16;
    } else {
        levelDiff /= 2;
        statDiff /= 8;
    }

    if ((g_CurrentAction->targetStatus & STATUS_FROG) == mask) {
        chance = STATUS_CHANCE_CERTAIN;
    }

    if ((g_CurrentAction->targetStatus & STATUS_SMALL) == mask) {
        chance = STATUS_CHANCE_CERTAIN;
    }

    if (g_CurrentAction->targetSlot < NUM_PARTY && (mask & (STATUS_HASTE | STATUS_SHIELD | STATUS_BERSERK))) {
        chance = STATUS_CHANCE_CERTAIN;
    }

    if (chance < STATUS_CHANCE_CERTAIN) {
        const s32 multiTargetFlags = TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE;

        chance += chance * g_CurrentAction->powerBonusPercent / 100;

        if (((g_CurrentAction->targetFlags & multiTargetFlags) != TARGET_MULTIPLE_DEFAULT) &&
            (g_CurrentAction->targetCount >= 2)) {
            chance = (chance * 2) / 3;
        }

        if (g_CurrentAction->quadraHitsLeft != 0) {
            chance >>= 1;
        }

        if ((u8)SysGetRandomByteRange(100) + 1 >= chance) {
            result = 0;
        }
    }

    if ((mask & STATUS_DEATH) && ((g_BattleWork.escapedUnitMask >> g_CurrentAction->targetSlot) & 1)) {
        result = 0;
    }

    return result;
}

// Shows a miss when none of the action's statuses changed anything on a target that isn't immune
static void BattleQueueUnassignedResultDisplay(BattleQueueTargetEntry* entry) {
    s8 impactIndex;

    if ((g_CurrentAction->statusChanges[STATUS_INFLICT] | g_CurrentAction->statusChanges[STATUS_CURE] |
         g_CurrentAction->statusChanges[STATUS_TOGGLE]) &
        ~g_CurrentAction->targetProtectionStatus) {
        impactIndex = entry->impactIndex;
        if (impactIndex == -1) {
            BattleCreateImpactData(entry, DAMAGE_TEXT_MISS, 0, -1, impactIndex); // no effect either: also -1
        }
    }
}

void BattleApplyDamageAndChargeLimitGauge(void) {
    BattleUnit* target = &g_BattleState.combatant[g_CurrentAction->targetSlot];
    s32 isHeal = g_CurrentAction->damageFlags & DAMAGE_HEAL;
    u32 oldValue;
    u32 baseCharge;
    s32 mult;
    s32 limitBar;

    if (g_CurrentAction->damage == 0) {
        return;
    }

    if (g_CurrentAction->damageFlags & DAMAGE_MP) {
        oldValue = target->curMP;
        target->curMP = SysAddSubWithMaxMinBound(oldValue, g_CurrentAction->damage, target->maxMP, isHeal);
        return;
    }

    oldValue = target->curHP;
    target->curHP = SysAddSubWithMaxMinBound(oldValue, g_CurrentAction->damage, target->maxHP, isHeal);
    if (target->curHP == 0 && oldValue != 0) {
        target->status |= STATUS_DEATH;

        if (g_CurrentAction->actionFlags & ACTION_MORPH) {
            BattleMorphEnemy();
        }
    }

    // only party members charge their limit gauge, and only from enemy attacks
    if (g_CurrentAction->targetSlot >= NUM_PARTY || g_CurrentAction->actorSlot < START_ENEMY || isHeal) {
        return;
    }

    if (g_CurrentAction->partyWork->limitLevel >= 4 ||
        g_BattleWork.turn[g_CurrentAction->targetSlot].miscFlags & BATTLE_MISC_TRANSFORMED) {
        return;
    }

    mult = 256;
    limitBar = g_CurrentAction->partyWork->limitBar;
    if (g_CurrentAction->partyWork->limitBreakHPDivisor == 0) {
        SysSetEngineErrorCode(BATTLE_ERROR_LIMIT_DIVISOR, g_CurrentAction->partyWork, limitBar);
        return;
    }

    // charge = damage * 300 / maxHP * 256 / limitBreakHPDivisor, doubled under
    // Fury and halved under Sadness, capped at a full gauge (255)
    baseCharge = g_CurrentAction->damage * 300 / target->maxHP;
    if (g_CurrentAction->targetStatus & STATUS_FURY) {
        mult = 512;
    } else if (g_CurrentAction->targetStatus & STATUS_SADNESS) {
        mult = 128;
    }
    limitBar += baseCharge * mult / g_CurrentAction->partyWork->limitBreakHPDivisor;
    if (limitBar > LIMIT_GAUGE_FULL) {
        limitBar = LIMIT_GAUGE_FULL;
    }

    g_CurrentAction->partyWork->limitBar = limitBar;
}

// BattleActionExecute settles the totals after the hits of each pass.
// With both bits set, HP reuses the amount already capped to MP. On a
// healing hit the MP branch also negates it before HP negates it again.
void BattleAddPendingAbsorb(s32 sourceSlot, s32 targetSlot, s32 amount, s32 kinds) {
    s32 isHeal = g_CurrentAction->damageFlags & DAMAGE_HEAL;

    if (kinds & ABSORB_MP) {
        if (targetSlot == g_CurrentAction->targetSlot) {
            if (g_CurrentAction->targetMP < amount) {
                amount = g_CurrentAction->targetMP;
            }
        }
        if (isHeal) {
            amount = -amount;
        }
        g_BattleWork.turn[sourceSlot].pendingMpAbsorb -= amount;
    }
    if (kinds & ABSORB_HP) {
        if (targetSlot == g_CurrentAction->targetSlot) {
            if (g_CurrentAction->targetHP < amount) {
                amount = g_CurrentAction->targetHP;
            }
        }
        if (isHeal) {
            amount = -amount;
        }
        g_BattleWork.turn[sourceSlot].pendingHpAbsorb -= amount;
    }
}

static void BattleApplyDefaultAbsorbEffect(void) {
    s32 damagedKind = ABSORB_HP;
    s32 kinds;

    if (g_CurrentAction->damageFlags & DAMAGE_MP) {
        damagedKind = ABSORB_MP;
    }
    kinds = g_CurrentAction->attackFlags & ATTACK_DRAIN_SAME ? 0 : ABSORB_MP | ABSORB_HP;

    BattleAddPendingAbsorb(g_CurrentAction->sourceSlot, g_CurrentAction->targetSlot, g_CurrentAction->damage,
                           damagedKind | kinds);
}

// Hit scripts and damage formulas

void BattleHitFormulaInit(void) {
    s32 scriptId;
    s32 scriptStart;
    u32 offset;

    scriptId = 0;
    offset = 0;
    scriptStart = 0;
    for (; offset < LEN(g_BattleHitFormulaOpcodeStream); offset++) {
        if (scriptId < LEN(g_BattleHitFormulaOffs)) {
            if (offset == scriptStart) {
                g_BattleHitFormulaOffs[scriptId] = offset;
                scriptId++;
            }
            if (g_BattleHitFormulaOpcodeStream[offset] == HIT_OPCODE_DELIM) {
                scriptStart = offset + 1;
            }
        }
    }
}

void BattleDmgFormulaRun(void) {
    BattleFormula damageFormula = g_BattleDmgFormulaJmpTbl[g_CurrentAction->dmgFormulaId];
    s32 scriptOffset = g_BattleHitFormulaOffs[g_CurrentAction->hitFormulaId];
    s32 opcode;

    // A miss still runs the rest of the script. Only the critical roll
    // checks ACTION_MISS before drawing its random number.
    while ((opcode = g_BattleHitFormulaOpcodeStream[scriptOffset++]) != HIT_OPCODE_DELIM) {
        g_BattleHitFormulaJmpTbl[opcode]();
    }

    // Test power before any effect can replace it. A miss can still
    // consume a damage variance roll.
    if (g_CurrentAction->power && (damageFormula != NULL)) {
        BattleApplyActionEffect(EFFECT_PHASE_BEFORE_FORMULA);
        damageFormula();
        BattleApplyActionEffect(EFFECT_PHASE_AFTER_FORMULA);
    }
}

void BattleSetFormulaAndAttackStat(void) {
    // Effects of the damage formulas A0-A8
    static const u8 weaponEffectIds[] = {
        /* 0xA0 */ ACTION_EFFECT_STATUS_COUNT,
        /* 0xA1 */ ACTION_EFFECT_NEAR_DEATH,
        /* 0xA2 */ ACTION_EFFECT_KO_ALLIES,
        /* 0xA3 */ ACTION_EFFECT_TARGET_LEVEL,
        /* 0xA4 */ ACTION_EFFECT_POWER_FROM_HP,
        /* 0xA5 */ ACTION_EFFECT_POWER_FROM_MP,
        /* 0xA6 */ ACTION_EFFECT_POWER_FROM_AP,
        /* 0xA7 */ ACTION_EFFECT_POWER_FROM_KILLS,
        /* 0xA8 */ ACTION_EFFECT_POWER_FROM_LIMIT,
#ifndef FF7_RETAIL
        // left behind the table by the assembler, other bytes in every release
        14,
        0,
        0,
#endif
    };

    s32 formulaIds = g_CurrentAction->formulaIds;
    s32 attack;
    u8 modifiers;

    // high nibble = hit-roll script (g_BattleHitFormulaOffs index)
    // low nibble = damage formula (g_BattleDmgFormulaJmpTbl index)
    g_CurrentAction->hitFormulaId = (formulaIds & 0xF0) >> 4;
    g_CurrentAction->dmgFormulaId = formulaIds & 0xF;

    modifiers = g_BattleFormulaModifierFlagsTable[g_CurrentAction->hitFormulaId];

    // Force the physical stat without changing the damage routine.
    if (modifiers & FORMULA_MODIFIER_FORCE_PHYSICAL) {
        g_CurrentAction->attackFlags &= ~ATTACK_MAGICAL;
    }

    // 6x and 7x share the second bank of damage routines.
    if (modifiers & FORMULA_MODIFIER_CUSTOM_DMG) {
        g_CurrentAction->dmgFormulaId |= DMG_FORMULA_SPECIAL;
    }

    // Ax uses its low nibble for a weapon effect. A0-A2 multiply the
    // rolled result, A3-A8 replace power before physical damage.
    if (modifiers & FORMULA_MODIFIER_SPECIAL_EFFECT) {
        g_CurrentAction->effectId = weaponEffectIds[g_CurrentAction->dmgFormulaId];
        g_CurrentAction->dmgFormulaId = DMG_FORMULA_PHYSICAL;
    }

    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL) {
        attack = g_BattleState.combatant[g_CurrentAction->actorSlot].magAttack;
        g_CurrentAction->attackStat = BattleApplyStatMult(g_CurrentAction->actorSlot, attack, STAT_MULT_MAG_ATTACK);
    } else {
        attack = g_BattleState.combatant[g_CurrentAction->actorSlot].physAttack;
        g_CurrentAction->attackStat = BattleApplyStatMult(g_CurrentAction->actorSlot, attack, STAT_MULT_PHYS_ATTACK);
    }
}

// Halve once for either barrier, then compute the bonus from the rounded result.
static s32 BattleApplyBarrierModifier(s32 damage) {
    if (g_CurrentAction->attackFlags & ATTACK_MAGICAL) {
        if (g_CurrentAction->targetStatus & STATUS_M_BARRIER) {
            g_CurrentAction->hitFlags |= ACTION_M_BARRIER;
        }
    } else if (g_CurrentAction->targetStatus & STATUS_BARRIER) {
        g_CurrentAction->hitFlags |= ACTION_BARRIER;
    }

    if (g_CurrentAction->hitFlags & (ACTION_BARRIER | ACTION_M_BARRIER)) {
        damage = damage / 2;
    }
    if (g_CurrentAction->powerBonusPercent != 0) {
        damage += (damage * g_CurrentAction->powerBonusPercent) / 100;
    }

    return damage;
}

// Quadra Magic always halves damage, even on a single target. Otherwise
// the 2/3 split applies only to multiple non-random targets.
static s32 BattleApplySplitModifier(s32 damage, s32 fullDamage) {
    if (fullDamage == 0) {
        if ((g_CurrentAction->targetCount < 2) || (g_CurrentAction->targetFlags & TARGET_RANDOM)) {
            fullDamage = 1;
        }
    }

    if (g_CurrentAction->quadraHitsLeft != 0) {
        damage >>= 1;
    } else if (fullDamage == 0) {
        damage = (damage * 2) / 3;
    }

    return damage;
}

// Sadness subtracts a truncated penalty. For example, 9 loses 2, leaving 7.
static s32 BattleApplySadnessDamageReduction(s32 damage) {
    if (g_CurrentAction->targetStatus & STATUS_SADNESS) {
        damage -= (damage * 3) / 10;
    }
    return damage;
}

// The random multiplier ranges from 3841/4096 to 1. Only zero becomes
// one. Negative results from a signed product overflow pass through.
static s32 BattleApplyRndModifier(s32 value) {
    value = (value * (SysGetRandomByteFromTable() + 4096 - 255)) >> 12;
    if (value == 0) {
        value = 1;
    }
    return value;
}

void BattleSetDamageNone(void) { g_CurrentAction->hitFlags |= ACTION_NO_DAMAGE; }

// Physical and magical attacks both scale power in sixteenths and
// remaining defence in 512ths. Divide once after the signed 32-bit product.
#define DAMAGE_DIVISOR (NORMAL_WEAPON_POWER * MAX_DEFENCE)

void BattleSetDamageAsPhysical(void) {
    s32 attack;
    s32 level;
    s32 targetSlot;
    s32 damageNumerator;
    s32 damage;
    s32 halveForRow;
    s32 scaledSum;
    s32 scaledProduct;
    s32 targetBackRow;

    if (!(g_CurrentAction->attackFlags & ATTACK_NO_SURE_CRITICAL)) {
        g_CurrentAction->damageFlags |= DAMAGE_CRITICAL;
    }

    // Truncate each level term separately before multiplying them.
    attack = g_CurrentAction->attackStat;
    level = g_CurrentAction->characterLevel;
    scaledProduct = (level * attack) / 32;
    scaledSum = (level + attack) / 32;
    damageNumerator = ((scaledProduct * scaledSum) + attack) * (MAX_DEFENCE - g_CurrentAction->targetDefense) *
                      g_CurrentAction->power;
    damage = damageNumerator / DAMAGE_DIVISOR;

    if (g_CurrentAction->damageFlags & DAMAGE_CRITICAL) {
        damage *= 2;
    }
    if (g_CurrentAction->attackerStatus & STATUS_BERSERK) {
        damage *= 3;
        damage >>= 1;
    }

    // Either participant in the back row incurs one penalty, even if both
    // are there. Enemy Attack checks rows regardless of the range flag.
    targetBackRow = g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags & UNIT_BACK_ROW;
    halveForRow = targetBackRow != 0;
    if ((g_CurrentAction->targetFlags & TARGET_SHORT_RANGE) || (g_CurrentAction->cmdIndex == CMD_ENEMY_ATTACK)) {
        if (g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags & UNIT_BACK_ROW) {
            halveForRow = 1;
        }
    } else {
        halveForRow = 0;
    }
    if (halveForRow) {
        damage = damage / 2;
    }

    targetSlot = g_CurrentAction->targetSlot;
    if (g_BattleState.combatant[targetSlot].stateFlags & UNIT_DEFENDING) {
        damage = damage / 2;
    }
    if (g_CurrentAction->facingFlags & FACING_BACK_ATTACK) {
        // The target supplies the rear attack multiplier in eighths.
        damage = (damage * g_BattleState.combatant[targetSlot].backDamageMult) >> 3;
    }
    if (g_CurrentAction->attackerStatus & STATUS_FROG) {
        damage >>= 2;
    }

    damage = BattleApplySadnessDamageReduction(damage);
    damage = BattleApplySplitModifier(damage, 0);
    damage = BattleApplyBarrierModifier(damage);
    if (g_CurrentAction->attackerStatus & STATUS_SMALL) {
        // Variance still consumes a byte and turns this zero into one.
        damage = 0;
    }
    g_CurrentAction->damage = BattleApplyRndModifier(damage);
}

void BattleSetDamageAsMagical(void) {
    s32 base;
    s32 damage;
    s32 fixedMultiTarget;

    base = (g_CurrentAction->attackStat + g_CurrentAction->characterLevel) * 6;
    damage = base * (MAX_DEFENCE - g_CurrentAction->targetDefense) * g_CurrentAction->power;

    // A fixed multi-target spell skips the 2/3 split.
    fixedMultiTarget =
        (g_CurrentAction->targetFlags & (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) == TARGET_MULTIPLE_DEFAULT;
    // Keep these nested. Separate assignments add an instruction with CC1.
    g_CurrentAction->damage = BattleApplyRndModifier(BattleApplyBarrierModifier(
        BattleApplySplitModifier(BattleApplySadnessDamageReduction(damage / DAMAGE_DIVISOR), fixedMultiTarget)));
}

// Fractional attacks use units of 1/32 of current or maximum HP/MP.
// Only Quadra Magic modifies this amount here. There is no variance roll.
#define FRACTIONAL_DAMAGE_SCALE 32

void BattleSetDamageFromCurrent(void) {
    s32 damage;

    if (g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP) {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].curHP;
    } else {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].curMP;
    }

    damage = damage * g_CurrentAction->power / FRACTIONAL_DAMAGE_SCALE;
    if (g_CurrentAction->quadraHitsLeft) {
        damage >>= 1;
    }
    g_CurrentAction->damage = damage;
}

void BattleSetDamageFromMax(void) {
    s32 damage;

    if (g_CurrentAction->attackFlags & ATTACK_DAMAGES_HP) {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].maxHP;
    } else {
        damage = g_BattleState.combatant[g_CurrentAction->targetSlot].maxMP;
    }

    damage = damage * g_CurrentAction->power / FRACTIONAL_DAMAGE_SCALE;
    if (g_CurrentAction->quadraHitsLeft) {
        damage >>= 1;
    }
    g_CurrentAction->damage = damage;
}

void BattleSetDamageAsCure(void) {
    s32 base = g_CurrentAction->attackStat + g_CurrentAction->characterLevel;
    s32 casterBonus = base * 3;
    s32 spellBonus = g_CurrentAction->power * 11;
    s32 damage = (spellBonus + casterBonus) * 2;

    damage = BattleApplySplitModifier(damage, 0);
    damage = BattleApplyBarrierModifier(damage);
    g_CurrentAction->damage = BattleApplyRndModifier(damage);
}

void BattleSetDamageAsFixed(void) { g_CurrentAction->damage = g_CurrentAction->power * 20; }

// At zero defence, each point of item power gives 16 damage before variance.
void BattleSetDamageAsItem(void) {
    s32 damageNumerator = g_CurrentAction->power * (MAX_DEFENCE - g_CurrentAction->targetDefense);
    g_CurrentAction->damage = BattleApplyRndModifier(damageNumerator / 32);
}

void BattleSetDamageAsFullCure(void) {
    if (g_CurrentAction->affinityFlags & AFFINITY_ABSORB) {
        g_CurrentAction->affinityFlags = AFFINITY_DEATH;
    } else {
        g_CurrentAction->affinityFlags = AFFINITY_FULL_CURE;
    }
}

void BattleSetDamageAsThrow(void) {
    g_CurrentAction->attackStat = g_CurrentAction->throwAttackPower * 2;
    BattleSetDamageAsPhysical();
}

void BattleSetDamageAsCoin(void) {
    s32 targetCount = SysCountActiveBits(g_CurrentAction->allowedTargetsMask);
    s32 perTarget = 0;

    // Round up each share using all allowed targets, including misses.
    if (targetCount != 0) {
        perTarget = (g_CurrentAction->power + (targetCount - 1)) / targetCount;
    }
    g_CurrentAction->damage = perTarget;
}

// White Wind heals as much as the caster's HP
void BattleSetDamageAsCurrentHp(void) {
    g_CurrentAction->damage = g_BattleWork.turn[g_CurrentAction->actorSlot].prevHP;
}

// ????: the HP that its user has lost
void BattleSetDamageAsMaxHpMinusCurrentHp(void) {
    s32 unitSlot = g_CurrentAction->actorSlot;
    g_CurrentAction->damage = g_BattleState.combatant[unitSlot].maxHP - g_BattleWork.turn[unitSlot].prevHP;
}

void BattleLowerFunc12(void) {}

void BattleLowerFunc13(void) {}

void BattleLowerFunc14(void) {}

void BattleLowerFunc15(void) {}

void BattleLowerFunc16(void) {}

void BattleLowerFunc17(void) {}

// Cait Sith's Dice multiplies the sum of all pips by 100 and by the
// largest group of matching faces. Two pairs still give just a 2x bonus.
#define DIE_FACES 6

void BattleSetDamageAsDice(void) {
    s32 i;
    s32 j;
    s32 numDice;
    s32 dieValue;
    s32 dieValues[LEN(g_BattleData.caitSithRolls) * 2];
    s32 diceSum;
    s32 matches;
    s32 mostMatches;

    numDice = g_CurrentAction->characterLevel / 10;
    if (numDice < 2) {
        numDice = 2;
    }
    if (numDice > 6) {
        numDice = 6;
    }

    for (i = 0; i < LEN(g_BattleData.caitSithRolls); i++) {
        g_BattleData.caitSithRolls[i] = 0xFF;
    }

    // Pack two zero-based faces per byte for the animation. Unused
    // nibbles stay at 0xF. Only damage counts faces from one to six.
    diceSum = 0;
    for (i = 0; i < numDice; i++) {
        dieValue = SysGetRandomByteRange(DIE_FACES);
        dieValues[i] = dieValue;
        diceSum += dieValue + 1;
        if (i & 1) {
            g_BattleData.caitSithRolls[i / 2] = (dieValue << 4) | (g_BattleData.caitSithRolls[i / 2] & 0xF);
        } else {
            g_BattleData.caitSithRolls[i / 2] = dieValue | 0xF0;
        }
        SysNextRndTablePos();
    }

    mostMatches = 0;
    for (i = 0; i < DIE_FACES; i++) {
        matches = 0;
        for (j = 0; j < numDice; j++) {
            if (dieValues[j] == i) {
                matches++;
            }
        }
        if (mostMatches < matches) {
            mostMatches = matches;
        }
    }

    diceSum *= 100 * mostMatches;
    g_CurrentAction->damage = diceSum;
}

// Chocobuckle counts escapes. PREVIEWS and the first JP release also
// multiply by the caster's level.
void BattleSetDamageAsNumOfEscapes(void) {
    g_CurrentAction->damage =
#ifdef ESCAPE_DAMAGE_IGNORES_LEVEL
        Savemap.memory_bank_1[BANK1_BATTLE_ESCAPES_LO] + Savemap.memory_bank_1[BANK1_BATTLE_ESCAPES_HI] * 256;
#else
        (Savemap.memory_bank_1[BANK1_BATTLE_ESCAPES_LO] + (Savemap.memory_bank_1[BANK1_BATTLE_ESCAPES_HI] << 8)) *
        g_CurrentAction->characterLevel;
#endif
}

// Sephiroth's Heartless Angel leaves 1 HP
void BattleSetDamageAsTargetHpMinusOne(void) {
    g_CurrentAction->damage = g_BattleState.combatant[g_CurrentAction->targetSlot].curHP - 1;
}

// Tonberry's Time Damage: hours * 100 + minutes of play
void BattleSetDamageAsPlayTime(void) {
    s32 minutes = Savemap.time / 60;
    g_CurrentAction->damage = (minutes / 60) * 100 + minutes % 60;
}

// Master Tonberry's Everyone's Grudge: 10 HP for each enemy the target has killed before this battle; only party
// members have the count
void BattleSetDamageAsKillCount(void) {
    s32 killCount = 0;

    if (g_CurrentAction->targetSlot < NUM_PARTY) {
        killCount = g_BattleWork.party[g_CurrentAction->targetSlot].partyMember->kill_count;
    }
    g_CurrentAction->damage = killCount * 10;
}

#ifdef AIRE_TAM_STORM_DAMAGE
// Emerald Weapon's Aire Tam Storm: 1111 for every materia of the target
void BattleSetDamageAsMateriaCount(void) {
    SavePartyMember* partyMember;
    s32 targetSlot;
    s32 equippedMateria;
    s32 slot;

    targetSlot = g_CurrentAction->targetSlot;
    equippedMateria = 0;
    if (targetSlot < NUM_PARTY) {
        slot = 0;
        partyMember = g_BattleWork.party[targetSlot].partyMember;
        for (; slot < NUM_MATERIA_ROW; slot++) {
            if (partyMember->materia_weapon[slot] != MATERIA_EMPTY) {
                equippedMateria++;
            }
            if (partyMember->materia_armor[slot] != MATERIA_EMPTY) {
                equippedMateria++;
            }
        }
    }
    g_CurrentAction->damage = equippedMateria * 1111;
}
#endif

// masks: the unit's elements and statuses of each BattleAffinityType, out of the given ones. The nullified statuses
// are left out unless they are all of the given ones
void BattleGetAffinityMasks(s32 elementMask, s32 statusMask, s32 unitSlot, BattleAffinityMasks* masks, s32 inAction,
                            s32 isRevive) {
    ActiveCharacterData* charData;
    s32 i;

    for (i = 0; i < NUM_AFFINITY_TYPES; i++) {
        masks->byType.elements[i] = 0;
        masks->byType.statuses[i] = 0;
    }

    if (unitSlot < NUM_PARTY) {
        charData = &g_ActiveCharacters[unitSlot];
        masks->byType.elements[AFFINITY_TYPE_HALF] = charData->halvedElements;
        masks->byType.elements[AFFINITY_TYPE_NULLIFY] = charData->nullifiedElements;
        masks->byType.elements[AFFINITY_TYPE_ABSORB] = charData->absorbedElements;
    } else if (unitSlot >= START_ENEMY) {
        SceneEnemy* enemy =
            &g_BattleWork.enemy[g_BattleData.activeEncounter.formation[unitSlot - START_ENEMY].enemyTypeIndex];
        for (i = 0; i < sizeof(enemy->affinityIds); i++) {
            s32 id = enemy->affinityIds[i];
            s32 type = enemy->affinityTypes[i];
            if (id != 0xFF) {
                masks->flat[(id / 32) * NUM_AFFINITY_TYPES + type] |= 1 << (id % 32);
            }
        }
    }

    masks->byType.statuses[AFFINITY_TYPE_NULLIFY] |= BattleGetStatusProtectionMask(unitSlot, inAction, isRevive);

    if (inAction != 0 && (g_BattleState.combatant[unitSlot].status & STATUS_SHIELD)) {
        masks->byType.elements[AFFINITY_TYPE_ABSORB] |= ELEMENTS_MAGIC;
        masks->byType.elements[AFFINITY_TYPE_NULLIFY] |= ELEMENTS_PHYSICAL;
    }

    masks->byType.elements[AFFINITY_TYPE_ABSORB] |= g_BattleState.combatant[unitSlot].elemAbsorbExtra;
    masks->byType.elements[AFFINITY_TYPE_NULLIFY] |= g_BattleState.combatant[unitSlot].elemImmuneExtra;

    if ((masks->byType.elements[AFFINITY_TYPE_NULLIFY] & ELEMENT_POISON) ||
        (masks->byType.statuses[AFFINITY_TYPE_NULLIFY] & STATUS_POISON)) {
        masks->byType.elements[AFFINITY_TYPE_NULLIFY] |= ELEMENT_POISON;
        masks->byType.statuses[AFFINITY_TYPE_NULLIFY] |= STATUS_POISON;
    }

    for (i = 0; i < NUM_AFFINITY_TYPES; i++) {
        masks->byType.elements[i] &= elementMask;
        masks->byType.statuses[i] &= statusMask;
        if (i == AFFINITY_TYPE_NULLIFY && masks->byType.statuses[AFFINITY_TYPE_NULLIFY] != statusMask) {
            masks->byType.statuses[AFFINITY_TYPE_NULLIFY] = 0;
        }
    }
}

// Bug: when opcode 96 takes a scalar element mask, its BattleScriptVm lies over g_CurrentAction. The attackFlags that
// BattleGetStatusProtectionMask reads are then the element mask, so a protection against poison counts only if the
// mask has the bit of ATTACK_USE_AFFINITY (Wind)
static s32 BattleUnitGetFirstAffinityIndex(s32 unitSlot, s32 elementMask, s32 statusMask) {
    BattleAffinityMasks masks;
    s32 i;

    BattleGetAffinityMasks(elementMask, statusMask, unitSlot, &masks, 0, 0);

    for (i = 0; i < NUM_AFFINITY_TYPES; i++) {
        if ((masks.byType.elements[i] & elementMask) || (masks.byType.statuses[i] & statusMask)) {
            break;
        }
    }

    if (i == NUM_AFFINITY_TYPES) {
        i = AFFINITY_TYPE_NORMAL;
    }

    return i;
}

// Leaves the units with a special affinity in scriptTargetMask
static void BattleScriptCheckAffinity(s32 unitMask, s32 elementMask, s32 statusMask) {
    u8 unused[64]; // the original has a stack frame that nothing uses
    s32 i;
    s32 affectedMask;
    s32 type;

    affectedMask = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleState.combatant[i].minElemInfluence = AFFINITY_TYPE_NORMAL;
        if ((unitMask >> i) & 1) {
            type = BattleUnitGetFirstAffinityIndex(i, elementMask, statusMask);
            if (type != AFFINITY_TYPE_NORMAL) {
                g_BattleState.combatant[i].minElemInfluence = type;
                affectedMask |= 1 << i;
            }
        }
    }
    g_BattleState.scriptTargetMask = affectedMask;
}

// An item disregards Shield, Resist and Death Force here, but not if it is used with W-Item
void BattleCalcAffinityFlags(void) {
    BattleAffinityMasks masks;
    s32 elements = g_CurrentAction->elements;
    s32 result = 0;
    s32 statusMask = 0;
    s32 i;
    s32 isNotItem;
    s32 isRevive;

    for (i = 0; i < LEN(g_CurrentAction->statusChanges); i++) {
        statusMask |= g_CurrentAction->statusChanges[i];
    }

    isNotItem = g_CurrentAction->queuedCmdIndex != CMD_ITEM;
    isRevive = g_CurrentAction->statusChanges[STATUS_CURE] & STATUS_DEATH;
    BattleGetAffinityMasks(elements, statusMask, g_CurrentAction->targetSlot, &masks, isNotItem, isRevive);

    if (g_CurrentAction->power != 0 && masks.byType.statuses[AFFINITY_TYPE_NULLIFY] != 0) {
        masks.byType.statuses[AFFINITY_TYPE_NULLIFY] = 0;
    }

    for (i = 0; i < LEN(masks.flat); i++) {
        if (masks.flat[i] != 0) {
            result |= 1 << (i % NUM_AFFINITY_TYPES);
        }
    }

    g_CurrentAction->affinityFlags = result & 0xFFFF;
    if (!(g_CurrentAction->attackFlags & ATTACK_USE_AFFINITY)) {
        g_CurrentAction->affinityFlags = 0;
    }
}

// Speed, status timers and the handlers for gaining or losing a status

void BattleUnitCalcSpeed(s32 unitSlot) {
    s32 status = g_BattleState.combatant[unitSlot].status;
    s32 varSpeed = 0;
    s16 constSpeed = 0;
    s32 atbIncrement;

    if (status & STATUS_IMPRISONED) {
        switch (g_BattleWork.imprisonedType) {
        case IMPRISONED_STOP:
        case IMPRISONED_STOP_POSE:
            status |= STATUS_STOP;
            break;
        case IMPRISONED_DRAIN:
            status |= STATUS_PARALYSIS;
            break;
        }
    }

    if (!(status & (STATUS_STOP | STATUS_DEATH))) {
        varSpeed = g_BattleWork.battleSpeed;
        constSpeed = BATTLE_CONST_SPEED_NORMAL / 2; // Slow

        if (!(status & STATUS_SLOW)) {
            varSpeed *= 2;
            constSpeed = BATTLE_CONST_SPEED_NORMAL; // Normal
            if (status & STATUS_HASTE) {
                varSpeed *= 2;
                constSpeed = BATTLE_CONST_SPEED_NORMAL * 2; // Haste
            }
        }
    }

    if (unitSlot < NUM_PARTY) {
        s32 totalDex =
            BattleApplyStatMult(unitSlot, g_BattleState.combatant[unitSlot].dexterity, STAT_MULT_DEXTERITY) + 50;
        atbIncrement = varSpeed * totalDex / g_BattleWork.avgPartyDexterity;
    } else {
        atbIncrement = (varSpeed * g_BattleState.combatant[unitSlot].dexterity) / g_BattleWork.avgPartyDexterity;
    }

    if (status & (STATUS_PARALYSIS | STATUS_PETRIFY | STATUS_SLEEP)) {
        atbIncrement = 0;
    }

    g_BattleWork.turn[unitSlot].varSpeed = varSpeed;
    g_BattleWork.turn[unitSlot].atbIncrement = atbIncrement;
    g_BattleWork.turn[unitSlot].constSpeed = constSpeed;
}

// The last two are not used
const u8 g_StatusTimerInitValues[18] = {30, 20, 60, 30, 127, 127, 10, 100, 127, 127, 64, 64, 0, 0, 0, 0, 0x8B, 0x0D};

static s32 BattleStatusBitToTimerIndex(s32 statusBit);
static void BattleRollCriticalHit(void);
static void BattleRollLevelHit(void);

void BattleUnitInitStatusTimer(s32 unitSlot, s32 statusBit, s32 gained) {
    s32 index = BattleStatusBitToTimerIndex(statusBit);
    if (index >= 0) {
        g_BattleWork.turn[unitSlot].statusTimers[index] = g_StatusTimerInitValues[index];
    }
}

// The status of each timer, 0xFF if none
const u8 g_StatusBitTable[16] = {10, 25, 21, 13, 16, 17, 3, 2, 15, 27, 20, 24, 0xFF, 0xFF, 0xFF, 0xFF};

// Indexed by HitRollOpcode, not the high nibble of the formula byte.
const BattleFormula g_BattleHitFormulaJmpTbl[8] = {
    /* 0 */ BattleRollPhysicalHit,
    /* 1 */ BattleRollMagicalHit,
    /* 2 */ BattleRollCriticalHit,
    /* 3 */ BattleUpperFunc03,
    /* 4 */ BattleUpperFunc03,
    /* 5 */ BattleUpperFunc03,
    /* 6 */ BattleRollManipulateHit,
    /* 7 */ BattleRollLevelHit,
};

void BattleUnitClearStatusTimer(s32 unitSlot, s32 statusBit, s32 gained) {
    // The statuses whose end the model shows at once
    const s32 shownTimers = 1 << TIMER_STOP | 1 << TIMER_PARALYSIS | 1 << TIMER_SLOW_NUMB | 1 << TIMER_SLEEP |
                            1 << TIMER_REGEN | 1 << TIMER_SHIELD | 1 << TIMER_PEERLESS;
    s32 index = BattleStatusBitToTimerIndex(statusBit);
    if (index >= 0) {
        g_BattleWork.turn[unitSlot].statusTimers[index] = 0;
        if ((shownTimers >> index) & 1) {
            BattleQueueShowStatus(unitSlot);
        }
    }
}

void BattlePostChangeSpeed(s32 unitSlot, s32 statusBit, s32 gained) { BattleUnitCalcSpeed(unitSlot); }

void BattleReleaseUnitReservedItems(); // the call below passes the slot as it is, without a conversion to s16

void BattlePostAddDeath(s32 unitSlot, s32 statusBit, s32 gained) {
    u16 stolenGil;
    u16 stolenItem;
    s32 manipulatedSlot;
    s32 i;

    if (unitSlot >= NUM_PARTY) {
        g_BattleState.combatant[unitSlot].stateFlags &= ~(UNIT_TARGETABLE | UNIT_AI_CONTROLLED);
    } else {
        g_BattleWork.party[unitSlot].limitBar = 0;
        if (g_BattleWork.turn[unitSlot].miscFlags & BATTLE_MISC_TRANSFORMED) {
            g_BattleWork.turn[unitSlot].miscFlags &= ~BATTLE_MISC_TRANSFORMED;
            g_BattleState.combatant[unitSlot].stateFlags &= ~UNIT_AI_CONTROLLED;
            BattleQueueEffect(unitSlot, ANIM_STEP_FORWARD, 0, 0, 0, 0, 0);
        }
        g_BattleState.combatant[unitSlot].maxHP = g_BattleWork.party[unitSlot].maxHP;
        BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_MAX_HP_MP, 0);
    }

    // Bug: for an enemy this reads past the end of party[]
    manipulatedSlot = g_BattleWork.party[unitSlot].manipulatedSlot;
    if (manipulatedSlot >= START_ENEMY) {
        g_BattleState.combatant[manipulatedSlot].status &= ~STATUS_MANIPULATE;
    }

    g_BattleState.combatant[unitSlot].curHP = 0;
    BattlePostChangeSpeed(unitSlot, statusBit, gained);

    g_BattleWork.turn[unitSlot].hpChangeRate = 0;
    g_BattleWork.delayedActions[unitSlot].priority = PRIORITY_EMPTY;
    BattleReleaseUnitReservedItems(unitSlot);

    for (i = 0; i < NUM_STATUS_TIMERS; i++) {
        g_BattleWork.turn[unitSlot].statusTimers[i] = 0;
    }

    for (i = 0; i < NUM_STAT_MULTS; i++) {
        g_BattleWork.turn[unitSlot].statMults[i] = 0;
    }

    if (!((g_BattleWork.escapedUnitMask >> unitSlot) & 1)) {
        stolenGil = g_BattleState.combatant[unitSlot].stolenGil;
        if (stolenGil != 0) {
            u16 strArg = stolenGil;
            g_BattleState.combatant[unitSlot].stolenGil = 0;
            Savemap.gil += stolenGil;
            BattleAddStringToDisplay(BATTLE_UNIT_NONE, BATTLE_TEXT_RECEIVED_GIL, 1, &strArg);
        }

        stolenItem = g_BattleState.combatant[unitSlot].stolenItem;
        if (stolenItem != ITEM_NONE) {
            u16 strArg = stolenItem;
            g_BattleState.combatant[unitSlot].stolenItem = ITEM_NONE;
            BattleQueueEvent(EVENT_QUEUE_VSYNC, g_CurrentAction->actorSlot, VSYNC_EVENT_RECEIVE_ITEM, stolenItem);
            BattleAddStringToDisplay(BATTLE_UNIT_NONE, BATTLE_TEXT_RECEIVED_ITEM, 1, &strArg);
        }
    }

    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_RESET_TURN, 0);
    BattleQueueShowStatus(unitSlot);
    BattleCancelQueuedActions(unitSlot, PRIORITY_COUNTER);
}

void BattlePostRemoveDeath(s32 unitSlot, s32 statusBit, s32 gained) {
    if (g_BattleState.combatant[unitSlot].curHP == 0) {
        g_BattleState.combatant[unitSlot].curHP = g_BattleState.combatant[unitSlot].maxHP;
    }

    if (unitSlot >= NUM_PARTY) {
        g_BattleState.combatant[unitSlot].stateFlags |= UNIT_TARGETABLE | UNIT_AI_CONTROLLED;
    }

    g_BattleState.combatant[unitSlot].stateFlags &= ~UNIT_KO_PROCESSED;
    g_BattleData.actors[unitSlot].deathType = g_BattleWork.turn[unitSlot].savedDeathType;

    BattlePostChangeSpeed(unitSlot, statusBit, gained);

    if (g_BattleState.combatant[unitSlot].status & STATUS_D_SENTENCE) {
        BattleUnitInitStatusTimer(unitSlot, STATUS_BIT_D_SENTENCE, 1);
    }

    if (g_BattleState.combatant[unitSlot].status & STATUS_BERSERK) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_ADD_BERSERK, 0);
    }

    g_BattleWork.ejectedUnitMask &= ~(1 << unitSlot);
}

void BattleRestoreBattleActionIfCan(s32 unitSlot, s32 statusBit, s32 gained) {
    if (!(g_BattleState.combatant[unitSlot].status &
          (STATUS_SLEEP | STATUS_CONFUSE | STATUS_STOP | STATUS_PETRIFY | STATUS_BERSERK | STATUS_PARALYSIS))) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_CHECK_TURN, 0);
    }
    if (!(g_BattleState.combatant[unitSlot].status &
          (STATUS_SLEEP | STATUS_STOP | STATUS_PETRIFY | STATUS_PARALYSIS))) {
        if ((g_BattleWork.turnReadyUnitMask >> unitSlot) & 1) {
            if (g_BattleWork.delayedActions[unitSlot].priority != PRIORITY_EMPTY) {
                BattleScheduleAction(&g_BattleWork.delayedActions[unitSlot]);
                g_BattleWork.delayedActions[unitSlot].priority = PRIORITY_EMPTY;
            }
        }
    }
}

void BattlePostAddConfuseBerserk(s32 unitSlot, s32 statusBit, s32 gained) {
    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_ADD_BERSERK, 0);
}

// Both statuses take the control away, so wait until neither is left
void BattlePostRemoveConfuseBerserk(s32 unitSlot, s32 statusBit, s32 gained) {
    if (!(g_BattleState.combatant[unitSlot].status & (STATUS_BERSERK | STATUS_CONFUSE))) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_REMOVE_BERSERK, 0);
        BattleRestoreBattleActionIfCan(unitSlot, statusBit, gained);
    }
}

void BattlePostAddIncapacity(s32 unitSlot, s32 statusBit, s32 gained) {
    s32 status;

    BattlePostChangeSpeed(unitSlot, statusBit, gained);
    BattleUnitInitStatusTimer(unitSlot, statusBit, gained);
    BattleQueueEvent(EVENT_QUEUE_VSYNC, unitSlot, VSYNC_EVENT_CLOSE_MENU, 0);

    status = g_BattleState.combatant[unitSlot].status & ~STATUS_MANIPULATE;
    g_BattleState.combatant[unitSlot].status = status;

    if (statusBit == STATUS_BIT_PETRIFY) {
        g_BattleState.combatant[unitSlot].status =
            status & ~(STATUS_SLEEP | STATUS_POISON | STATUS_CONFUSE | STATUS_REGEN | STATUS_DUAL_DRAIN);
    }
}

void BattlePostRemoveIncapacity(s32 unitSlot, s32 statusBit, s32 gained) {
    BattlePostChangeSpeed(unitSlot, statusBit, gained);
    BattleUnitClearStatusTimer(unitSlot, statusBit, gained);
    BattleRestoreBattleActionIfCan(unitSlot, statusBit, gained);
}

void BattlePostRefreshMenus(s32 unitSlot, s32 statusBit, s32 gained) {
    BattleQueueEvent(EVENT_QUEUE_MAIN, unitSlot, MAIN_EVENT_MENU_LIST_FLAGS, MENU_LIST_DIRTY_ALL);
}

void BattleUnitSetHpChangeRate(s32 unitSlot, s32 statusBit, s32 gained) {
    s32 amount;
    s32 status;
    s32 step;

    amount = 0;
    step = g_BattleState.combatant[unitSlot].maxHP >> 5;
    status = g_BattleState.combatant[unitSlot].status;
    if (status & STATUS_IMPRISONED) {
        if (g_BattleWork.imprisonedType == IMPRISONED_DRAIN) {
            status |= STATUS_DUAL_DRAIN;
        }
    }
    if (status & STATUS_REGEN) {
        amount += step;
    }
    if (status & STATUS_DUAL_DRAIN) {
        amount -= step;
    }
    g_BattleWork.turn[unitSlot].hpChangeRate = amount;
    if (gained != 0) {
        BattleUnitInitStatusTimer(unitSlot, statusBit, gained);
    } else {
        BattleUnitClearStatusTimer(unitSlot, statusBit, 0);
    }
}

// The fourth reflection takes the status away
void BattlePostAddReflect(s32 unitSlot, s32 statusBit, s32 gained) { g_BattleWork.turn[unitSlot].reflectsLeft = 3; }

void BattlePostChangeImprisoned(s32 unitSlot, s32 statusBit, s32 gained) {
    switch (g_BattleWork.imprisonedType) {
    case IMPRISONED_DRAIN:
        BattleUnitSetHpChangeRate(unitSlot, statusBit, gained);
        /* fallthrough */
    case IMPRISONED_STOP:
    case IMPRISONED_STOP_POSE:
        if (gained != 0) {
            BattlePostAddIncapacity(unitSlot, statusBit, gained);
        } else {
            BattlePostRemoveIncapacity(unitSlot, statusBit, 0);
        }
        break;
    }

    if (g_BattleWork.imprisonedType == IMPRISONED_STOP_POSE) {
        g_BattleState.combatant[unitSlot].idleActionOverride = gained ? IDLE_IMPRISONED : 0;
    }
}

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
    BattleQueueShowStatus(unitSlot);
}

void BattlePostShowStatus(s32 unitSlot, s32 statusBit, s32 gained) { BattleQueueShowStatus(unitSlot); }

// Runs the gain/loss handler for each status bit that changed since the last call, after
// stripping a dead unit's statuses. Returns 1 if a handler changed a unit's status again
s32 BattleProcessStatusChanges(void) {
    const s32 keepOnDeath = STATUS_DEATH | STATUS_FROG | STATUS_SMALL | STATUS_IMPRISONED;
    s32 changed = 0;
    s32 i;
    s32 j;

    // A dead unit loses every status except these and the ones in its statusProtectionMask
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (g_BattleState.combatant[i].status & STATUS_DEATH) {
            g_BattleState.combatant[i].status &= g_BattleWork.turn[i].statusProtectionMask | keepOnDeath;
        }
    }

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        s32 status = g_BattleState.combatant[i].status;
        s32 prevStatus = g_BattleState.combatant[i].prevStatus;
        s32 handlersRun = 0;

        g_BattleState.combatant[i].prevStatus = status;
        if (g_BattleState.combatant[i].actorId == -1) {
            continue;
        }

        if (prevStatus != status) {
            s32 bit = 1;
            s32 diff = prevStatus ^ status;

            for (j = 0; j < LEN(g_BattleStatusGainHandlerIds); j++, bit <<= 1) {
                if (bit & diff) {
                    s32 gained = (bit & status) != 0;
                    u8 handler = gained ? g_BattleStatusGainHandlerIds[j] : g_BattleStatusLossHandlerIds[j];
                    if (handler != NO_STATUS_HANDLER) {
                        // Each changed status has its own timer, even when two use the same handler.
                        s32 handlerBit = (1 << handler) & ~(1 << ON_STATUS_START_TIMER | 1 << ON_STATUS_CLEAR_TIMER);

                        if (!(handlersRun & handlerBit)) {
                            handlersRun |= handlerBit;
                            g_BattleStatusChangeHandlers[handler](i, j, gained);
                        }
                    }
                }
            }
        }

        if (g_BattleState.combatant[i].prevStatus != g_BattleState.combatant[i].status) {
            changed = 1;
        }
    }

    return changed;
}

static s32 BattleStatusBitToTimerIndex(s32 statusBit) {
    s32 result;
    s32 i;

    result = -1;
    for (i = 0; i < LEN(g_StatusBitTable); i++) {
        if (g_StatusBitTable[i] == statusBit) {
            result = i;
        }
    }
    return result;
}

// Returns the statuses that the unit is protected against now, none for an action without ATTACK_USE_AFFINITY
// inAction: Resist and Death Force count too; isRevive: the action cures Death
s32 BattleGetStatusProtectionMask(s32 unitSlot, s32 inAction, s32 isRevive) {
    s32 statusProtectionMask;

    statusProtectionMask = g_BattleWork.turn[unitSlot].statusProtectionMask;
    if (g_BattleWork.turn[unitSlot].miscFlags & BATTLE_MISC_TRANSFORMED) {
        statusProtectionMask |= (STATUS_BERSERK | STATUS_FROG | STATUS_CONFUSE);
    }

    if (inAction != 0) {
        if (g_BattleState.combatant[unitSlot].status & STATUS_RESIST) {
            statusProtectionMask |= ~(STATUS_RESIST | STATUS_IMPRISONED);
        }
        if (g_BattleState.combatant[unitSlot].status & STATUS_DEATH_FORCE) {
            statusProtectionMask |= STATUS_DEATH;
        }
    }

    if (g_BattleState.combatant[unitSlot].status & STATUS_PEERLESS) {
        statusProtectionMask |= ~STATUS_IMPRISONED;
    }

    // Haste and Slow replace each other, so locking one locks both
    if (statusProtectionMask & (STATUS_HASTE | STATUS_SLOW)) {
        statusProtectionMask |= (STATUS_HASTE | STATUS_SLOW);
    }

    if ((unitSlot < NUM_PARTY) && (isRevive != 0)) {
        statusProtectionMask &= ~STATUS_DEATH;
    }

    if (g_BattleState.combatant[unitSlot].stateFlags & UNIT_DEATH_IMMUNE) {
        statusProtectionMask |= STATUS_DEATH;
    }

    // Protection against death is also protection against D.Sentence
    if (statusProtectionMask & STATUS_DEATH) {
        statusProtectionMask |= STATUS_D_SENTENCE;
    }

    if (!(g_CurrentAction->attackFlags & ATTACK_USE_AFFINITY)) {
        statusProtectionMask = 0;
    }

    return statusProtectionMask;
}

// Target selection. An action can lose targets to range or formation and pick replacements.

void BattleSelectTargets(void) {
    const u8 invalidSlot = -1;
    const s32 livingOnlyFlags = ATTACK_HITS_LIVING | ATTACK_NO_DEAD_TARGETS;
    const s32 noMultiTargetFlags = ACTION_MULTI_TARGET | ACTION_ALL_USED_UP;
    s32 targetFlags = g_CurrentAction->targetFlags;
    s32 validTargets = g_BattleData.unitPresentMask;
    s32 invalidTargets;
    s32 targetMultiple;
    s32 i;

    if (!(g_CurrentAction->actionFlags & ACTION_TARGET_DEPARTED)) {
        validTargets &= g_BattleData.targetableMask;
        if ((g_CurrentAction->attackFlags & livingOnlyFlags) != livingOnlyFlags) {
            validTargets |= g_BattleData.downedActors & ~g_BattleWork.escapedUnitMask;
        }
    } else {
        validTargets |= g_BattleData.downedActors;
    }

    invalidTargets = (g_CurrentAction->allowedTargetsMask ^ validTargets) & g_CurrentAction->allowedTargetsMask;
    if (invalidTargets != 0) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (((invalidTargets >> i) & 1) && g_BattleWork.turn[i].successorSlot != invalidSlot) {
                g_CurrentAction->allowedTargetsMask |= (1 << g_BattleWork.turn[i].successorSlot);
            }
        }
    }

    if (targetFlags == 0) {
        g_CurrentAction->allowedTargetsMask = 1 << g_CurrentAction->actorSlot;
    } else {
        targetMultiple = 0;
        if (targetFlags & TARGET_ALL_ROWS) {
            g_CurrentAction->allowedTargetsMask = g_BattleData.targetableMask & ~g_BattleData.downedActors;
        } else {
            s32 isConfused = 0;
            s32 startEnemyRow = targetFlags & TARGET_START_ENEMY_ROW;
            s32 targetTeamMask;
            s32 targetParty;

            targetParty = startEnemyRow != 0;
            if (g_CurrentAction->actorSlot < START_ENEMY) {
                targetParty ^= 1;
            }

            if (g_CurrentAction->cmdIndex != CMD_SUMMON && g_CurrentAction->cmdIndex != CMD_LIMIT) {
                if (g_BattleState.combatant[g_CurrentAction->actorSlot].status & (STATUS_CONFUSE | STATUS_MANIPULATE)) {
                    targetParty ^= 1;
                }

                if (g_BattleState.combatant[g_CurrentAction->actorSlot].status & STATUS_CONFUSE) {
                    isConfused = 1;
                }
            }

            if ((targetFlags & (TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE)) == TARGET_MULTIPLE_DEFAULT) {
                targetMultiple = 1;
            }

            if (g_CurrentAction->quadraHitsLeft != 0) {
                targetMultiple = 1;
                targetFlags |= TARGET_MULTIPLE_DEFAULT;
            }

            targetTeamMask = targetParty ? ALLY_TEAM_MASK : ENEMY_TEAM_MASK;

            if (isConfused) {
                g_CurrentAction->allowedTargetsMask = targetTeamMask;
                if (!(g_CurrentAction->actionFlags & ACTION_MULTI_TARGET)) {
                    g_CurrentAction->allowedTargetsMask = SysSelectRandomBit(targetTeamMask);
                }
            }

            if (targetFlags & TARGET_ONE_ROW_ONLY) {
                validTargets &= targetTeamMask;
            } else if (targetFlags & TARGET_SHORT_RANGE) {
                validTargets &= g_BattleData.shortRangeTargetMask;
            }

            g_CurrentAction->allowedTargetsMask &= validTargets;
            targetTeamMask &= validTargets;

            if (!(g_CurrentAction->actionFlags & ACTION_FIXED_TARGETS)) {
                if ((g_CurrentAction->allowedTargetsMask &&
                     (SysCountActiveBits(g_CurrentAction->initialTargetMask) >= 2)) ||
                    targetMultiple) {
                    if (g_CurrentAction->allowedTargetsMask & ALLY_TEAM_MASK) {
                        validTargets &= ALLY_TEAM_MASK;
                    } else {
                        validTargets &= ENEMY_TEAM_MASK;
                    }

                    if (!(g_CurrentAction->allowedTargetsMask & g_BattleData.unitZoneMask[0])) {
                        validTargets &= ~g_BattleData.unitZoneMask[0];
                    }
                    if (!(g_CurrentAction->allowedTargetsMask & g_BattleData.unitZoneMask[2])) {
                        validTargets &= ~g_BattleData.unitZoneMask[2];
                    }
                    g_CurrentAction->allowedTargetsMask = validTargets;
                }

                if (g_CurrentAction->allowedTargetsMask == 0) {
                    if (targetFlags & TARGET_MULTIPLE_DEFAULT) {
                        if ((targetFlags & TARGET_TOGGLE_MULTIPLE) &&
                            !(g_CurrentAction->actionFlags & ACTION_MULTI_TARGET)) {
                            targetTeamMask = SysSelectRandomBit(targetTeamMask);
                        }
                    }
                    g_CurrentAction->allowedTargetsMask = targetTeamMask;
                }

                if (!(targetFlags & TARGET_MULTIPLE_DEFAULT) ||
                    ((g_CurrentAction->actionFlags & noMultiTargetFlags) == noMultiTargetFlags)) {
                    g_CurrentAction->allowedTargetsMask = SysSelectRandomBit(g_CurrentAction->allowedTargetsMask);
                }
            }

            // Restrict targets to either side in the case of a pincer/side attack
            if ((g_CurrentAction->allowedTargetsMask & g_BattleData.unitZoneMask[0]) &&
                (g_CurrentAction->allowedTargetsMask & g_BattleData.unitZoneMask[2])) {
                s32 zoneIndex = SysGetRandomByteFromTable() & 2; // 0 or 2
                g_CurrentAction->allowedTargetsMask &= g_BattleData.unitZoneMask[zoneIndex];
                g_CurrentAction->sequenceTargetsMask &= g_BattleData.unitZoneMask[zoneIndex];
            }
        }
    }

    if (g_CurrentAction->initialTargetMask == 0) {
        g_CurrentAction->initialTargetMask = g_CurrentAction->allowedTargetsMask;
    }
}

// Timer updates. VSync accumulates fractions in one buffer while the main loop consumes the other.
static s32 BattleUnitGetPendingConstTicks(s32 unitSlot) {
    return BATTLE_CONST_TICKS(g_BattleConstTimerAccum[g_BattleTimerBufferIndex][unitSlot]);
}

// Called from BATTLE_Main; consumes the set filled by BattleAdvanceTimers
void BattleProcessTimers(void) {
    s32* varTimerAccum;
    s32* constTimerAccum;
    s32 bufferIndex = g_BattleTimerBufferIndex;
    s32 globalTicks;
    s32 i;
    s32 k;

    constTimerAccum = g_BattleConstTimerAccum[bufferIndex];
    varTimerAccum = g_BattleVarTimerAccum[bufferIndex];

    g_BattleTimerBufferIndex ^= 1;
    globalTicks = BATTLE_TICKS(g_BattleGlobalTimerAccum[bufferIndex]);
    g_BattleGlobalTimerAccum[bufferIndex] = BATTLE_TIMER_FRAC(g_BattleGlobalTimerAccum[bufferIndex]);

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        s32 hpChangeRate = g_BattleWork.turn[i].hpChangeRate;
        s32 varTimerInc = varTimerAccum[i];
        s32 constTimerInc = constTimerAccum[i];
        s32 varTicks;
        s32 constTicks;
        s32 hpChange;
        s32 deltaHP;
        s32 varTimer;
        s32 constTimer;

        varTimer = g_BattleVarTimerFrac[i] + varTimerInc;
        g_BattleVarTimerFrac[i] = BATTLE_TIMER_FRAC(varTimer);

        constTimer = g_BattleConstTimerFrac[i] + constTimerInc;
        g_BattleConstTimerFrac[i] = BATTLE_CONST_FRAC(constTimer);

        hpChange = g_BattleHpChangeFrac[i] + varTimerInc * hpChangeRate;
        g_BattleHpChangeFrac[i] = BATTLE_HP_FRAC(hpChange);

        varTimerAccum[i] = 0;
        constTimerAccum[i] = 0;

        varTicks = BATTLE_TICKS(varTimer);
        constTicks = BATTLE_CONST_TICKS(constTimer);
        deltaHP = BATTLE_HP_DELTA(hpChange);

        if (!(g_BattleState.combatant[i].status & STATUS_DEATH)) {
            s32 maxHP = g_BattleState.combatant[i].maxHP;
            s32 newHP = g_BattleState.combatant[i].curHP + deltaHP;
            // Bug: a unit that gets to exactly 0 HP lives on until the next loss
            if (newHP < 0) {
                g_BattleState.combatant[i].status |= STATUS_DEATH;
                BattleProcessUnitKilled(i, i, 1);
                BattleExecFormationAIScripts();
                newHP = 0;
            } else if (maxHP < newHP) {
                newHP = maxHP;
            }
            g_BattleState.combatant[i].curHP = newHP;
        }

        for (k = 0; k < NUM_STATUS_TIMERS; k++) {
            s32 timer = g_BattleWork.turn[i].statusTimers[k];
            s32 delta;

            if (timer) {
                switch (k) {
                case TIMER_STOP:
                    delta = globalTicks;
                    break;

                case TIMER_D_SENTENCE:
                case TIMER_SLOW_NUMB:
                    delta = constTicks;
                    break;

                default:
                    delta = varTicks;
                    break;
                }

                timer -= delta;

                if (timer < 0) {
                    timer = 0;
                }
                if (timer == 0) {
                    BattleQueueEvent(EVENT_QUEUE_MAIN, i, k, k);
                }

                g_BattleWork.turn[i].statusTimers[k] = timer;
            }
        }
    }
}

// Called from the VSync callback, but not while BattleIsTimeStopped
void BattleAdvanceTimers(void) {
    s32* varTimerAccum = g_BattleVarTimerAccum[g_BattleTimerBufferIndex];
    s32* constTimerAccum = g_BattleConstTimerAccum[g_BattleTimerBufferIndex];
    s32 i;

    g_BattleGlobalTimerAccum[g_BattleTimerBufferIndex] += g_BattleWork.battleSpeed;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        varTimerAccum[i] += g_BattleWork.turn[i].varSpeed;
        constTimerAccum[i] += g_BattleWork.turn[i].constSpeed;
    }
}

// Copies party HP/MP and Barrier/M-Barrier timers, adjusted
// by the pending var ticks, into g_ActiveCharacters
void BattleUpdatePartyGauges(void) {
    s32* varTimerAccum = g_BattleVarTimerAccum[g_BattleTimerBufferIndex];
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        s32 hpChangeRate = g_BattleWork.turn[i].hpChangeRate;
        s32 varTimerInc = varTimerAccum[i];
        s32 prevMP = g_BattleWork.turn[i].prevMP;
        s32 newHP = g_BattleWork.turn[i].prevHP;
        s32 barrierTimer = g_BattleWork.turn[i].statusTimers[TIMER_BARRIER];
        s32 mbarrierTimer = g_BattleWork.turn[i].statusTimers[TIMER_M_BARRIER];

        newHP += BATTLE_HP_DELTA(hpChangeRate * varTimerInc);

        if (newHP < 0) {
            newHP = 0;
        } else if (g_BattleState.combatant[i].maxHP < newHP) {
            newHP = g_BattleState.combatant[i].maxHP;
        }

        barrierTimer -= BATTLE_TICKS(varTimerInc);
        mbarrierTimer -= BATTLE_TICKS(varTimerInc);
        if (barrierTimer < 0) {
            barrierTimer = 0;
        }
        if (mbarrierTimer < 0) {
            mbarrierTimer = 0;
        }

        if (!(g_BattleState.setupFlags & BATTLE_MODE_PAUSED)) {
            g_ActiveCharacters[i].hp = newHP;
            g_ActiveCharacters[i].mp = prevMP;
        }

        g_ActiveCharacters[i].barrierGauge = barrierTimer * 2;
        g_ActiveCharacters[i].mBarrierGauge = mbarrierTimer * 2;
    }
}

// Hit rolls. The formula script chooses which tests to run against the current target.
static void BattleApplyTargetFacing(void);
static s32 BattleApplyFuryHitChanceReduction(s32 hitChance);
static s32 BattleGetRndPercent(void);

#define HIT_CHANCE_UNSET (-1)
#define HIT_CHANCE_AUTO 255
#define AUTO_HIT_AFFINITIES (AFFINITY_DEATH | AFFINITY_SURE_HIT | AFFINITY_NULLIFY | AFFINITY_ABSORB)

void BattleRollPhysicalHit(void) {
    BattleUnit* attacker = &g_BattleState.combatant[g_CurrentAction->actorSlot];
    s32 attackerDefPercent;
    s32 targetDefPercent;
    s32 baseHitChance;
    s32 luckyRoll;
    s32 hitChance;
    s32 dexterity;

    const u32 vulnerableStatusMask = STATUS_DEATH | STATUS_SLEEP | STATUS_CONFUSE | STATUS_STOP | STATUS_PETRIFY |
                                     STATUS_MANIPULATE | STATUS_PARALYSIS;

    BattleResolveAttackFacing();

    hitChance = HIT_CHANCE_UNSET;
    if (g_CurrentAction->facingFlags & FACING_BACK_ATTACK) {
        hitChance = HIT_CHANCE_AUTO;
    }

    if (g_CurrentAction->affinityFlags & AUTO_HIT_AFFINITIES) {
        hitChance = HIT_CHANCE_AUTO;
    }

    // Queue the three cures before luck can override a forced hit.
    if (g_CurrentAction->targetStatus & vulnerableStatusMask) {
        if (g_CurrentAction->targetStatus & STATUS_SLEEP) {
            g_CurrentAction->targetStatusChanges[STATUS_CURE] |= STATUS_SLEEP;
        }
        if (g_CurrentAction->targetStatus & STATUS_CONFUSE) {
            g_CurrentAction->targetStatusChanges[STATUS_CURE] |= STATUS_CONFUSE;
        }
        if (g_CurrentAction->targetStatus & STATUS_MANIPULATE) {
            g_CurrentAction->targetStatusChanges[STATUS_CURE] |= STATUS_MANIPULATE;
        }
        hitChance = HIT_CHANCE_AUTO;
    }

    if (g_CurrentAction->hitFlags & ACTION_COVERED) {
        hitChance = HIT_CHANCE_AUTO;
    }

    dexterity = BattleApplyStatMult(g_CurrentAction->actorSlot, attacker->dexterity, STAT_MULT_DEXTERITY);
    baseHitChance = g_CurrentAction->targetAttackPercent + dexterity / 4;
    attackerDefPercent = BattleCalcDefPercent(g_CurrentAction->actorSlot);
    targetDefPercent = BattleCalcDefPercent(g_CurrentAction->targetSlot);

    // The attacker's own Df% improves accuracy. Only the target's Df% subtracts.
    if (hitChance == HIT_CHANCE_UNSET) {
        hitChance = (baseHitChance + attackerDefPercent) - targetDefPercent;
        hitChance = BattleApplyFuryHitChanceReduction(hitChance);
    }

    // A threshold of 1 still misses every ordinary roll.
    if (hitChance <= 0) {
        hitChance = 1;
    }

    // Both sides use one roll. The attacker wins ties. Only a party member
    // facing an enemy can evade this way, even against a forced hit.
    luckyRoll = SysGetRandomByteRange(100);
    if (luckyRoll < (g_BattleState.combatant[g_CurrentAction->actorSlot].luck >> 2)) {
        hitChance = HIT_CHANCE_AUTO;
    } else if (g_CurrentAction->actorSlot >= START_ENEMY && (g_CurrentAction->targetSlot < NUM_PARTY) &&
               (luckyRoll < (g_BattleState.combatant[g_CurrentAction->targetSlot].luck >> 2))) {
        hitChance = 0;
    }

    // Strict comparison. Even 100 misses on a roll of 0xFFFF.
    if (BattleGetRndPercent() < hitChance) {
        BattleApplyTargetFacing();
        return;
    }

    g_CurrentAction->hitFlags |= ACTION_MISS;
}

void BattleRollMagicalHit(void) {
    s32 hitChance = g_CurrentAction->targetAttackPercent;
    s32 halfTargetLevel = g_BattleState.combatant[g_CurrentAction->targetSlot].level >> 1;
    s32 levelAdjustment = g_CurrentAction->characterLevel - halfTargetLevel;
    // Both bytes are consumed even when a check below guarantees the hit.
    s32 evadeRoll = SysGetRandomByteRange(100);
    s32 hitRoll = SysGetRandomByteRange(100) + 1;

    const u32 vulnerableStatusMask =
        STATUS_DEATH | STATUS_SLEEP | STATUS_CONFUSE | STATUS_STOP | STATUS_PETRIFY | STATUS_PARALYSIS;

    if (hitChance >= HIT_CHANCE_AUTO) {
        return;
    }

    if (g_CurrentAction->affinityFlags & AUTO_HIT_AFFINITIES) {
        return;
    }

    // Auto-hit if the ability is reflectable and the target has Reflect
    if (!(g_CurrentAction->attackFlags & ATTACK_NO_REFLECT) && (g_CurrentAction->targetStatus & STATUS_REFLECT)) {
        return;
    }

    // Auto-hit if the ability inflicts no status and the target has a vulnerable status
    if (!g_CurrentAction->statusChanges[STATUS_INFLICT] && (g_CurrentAction->targetStatus & vulnerableStatusMask)) {
        return;
    }

    // Fury affects At% before the level adjustment.
    hitChance = BattleApplyFuryHitChanceReduction(hitChance);

    // Evade rolls 0..99, accuracy rolls 1..100. Equality favors a miss
    // on the accuracy check and a hit on the evasion check.
    if (evadeRoll >= g_BattleState.combatant[g_CurrentAction->targetSlot].magEvade &&
        hitRoll < hitChance + levelAdjustment) {
        return;
    }

    g_CurrentAction->hitFlags |= ACTION_MISS;
}

static void BattleRollCriticalHit(void) {
    s32 critChance;
    s32 attackerSlot;
    s32 targetSlot;
    s32 adjustedLuck;

    attackerSlot = g_CurrentAction->actorSlot;
    targetSlot = g_CurrentAction->targetSlot;
    if (!(g_CurrentAction->hitFlags & ACTION_MISS)) {
        critChance = HIT_CHANCE_AUTO;
        if (!(g_CurrentAction->attackerStatus & STATUS_LUCKY_GIRL)) {
            adjustedLuck = (g_CurrentAction->characterLevel + g_BattleState.combatant[attackerSlot].luck) -
                           g_BattleState.combatant[targetSlot].level;
            // Negative adjusted luck rounds toward zero before the weapon bonus.
            critChance = adjustedLuck / 4;
            if (attackerSlot < NUM_PARTY) {
                critChance += g_BattleWork.setup[attackerSlot].criticalHitChance;
            }
        }
        // Equality succeeds here. Lucky Girl still consumes the roll.
        if (critChance >= BattleGetRndPercent()) {
            g_CurrentAction->damageFlags |= DAMAGE_CRITICAL;
        }
    }
}

// A zero At% skips the divisibility test entirely.
static void BattleRollLevelHit(void) {
    if ((g_CurrentAction->attackPercent != 0) &&
        ((g_CurrentAction->targetLevel % g_CurrentAction->attackPercent) != 0)) {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }
}

void BattleRollManipulateHit(void) {
    s32 targetSlot = g_CurrentAction->targetSlot;
    s32 success = 0;
    u16 msgArgs[2];
    s32 chance;
    s32 i;

    // fails if a party member is already manipulating the target
    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleWork.party[i].manipulatedSlot == targetSlot) {
            break;
        }
    }

    if (i == NUM_PARTY && targetSlot >= START_ENEMY && g_CurrentAction->actorSlot < NUM_PARTY &&
        g_BattleWork.party[g_CurrentAction->actorSlot].manipulatedSlot == 0 &&
        !(g_CurrentAction->targetStatus & STATUS_MANIPULATE) && g_BattleWork.turn[targetSlot].atbIncrement &&
        !(g_CurrentAction->affinityFlags & AFFINITY_NULLIFY)) {
        chance = 50 + g_CurrentAction->characterLevel - g_CurrentAction->targetLevel;
        if (chance < 0) {
            chance = 0;
        }

        // Mega-all adjustment: reduce accuracy if 2 or more enemies targeted
        if (g_CurrentAction->targetCount >= 2) {
            chance = (chance * 4) / 5;
        }

        if (g_CurrentAction->quadraHitsLeft) {
            chance = chance >> 1;
        }

        if (g_CurrentAction->affinityFlags & AFFINITY_SURE_HIT) {
            chance = 255;
        }

        if (g_BattleWork.turn[g_CurrentAction->actorSlot].accessoryEffectId == ACCESSORY_EFFECT_HYPNO_CROWN &&
            chance < 100) {
            chance = 100;
        }

        if (SysGetRandomByteRange(100) < chance) {
            success = 1;
        }
    }

    if (success) {
        msgArgs[0] = targetSlot;
        msgArgs[1] = 0xFFFF;

        if (g_BattleWork.turn[targetSlot].nameLetterIndex != 0xFF) {
            msgArgs[1] = g_BattleWork.turn[targetSlot].nameLetterIndex;
        }

        g_BattleWork.party[g_CurrentAction->actorSlot].manipulatedSlot = targetSlot;
        BattleAddStringToDisplay(g_CurrentAction->actorSlot, BATTLE_TEXT_MANIPULATED, 1, msgArgs);
        g_CurrentAction->endTextId = -1;
    } else {
        g_CurrentAction->hitFlags |= ACTION_MISS;
    }
}

void BattleUpperFunc03(void) {}

s32 BattleCalcDefPercent(s32 unitSlot) {
    s32 evade;

    if (unitSlot < START_ENEMY) {
        evade = g_BattleState.combatant[unitSlot].dexterity / 4 + g_BattleState.combatant[unitSlot].physEvade;
    } else {
        evade = g_BattleState.combatant[unitSlot].physEvade;
    }
    return BattleApplyStatMult(unitSlot, evade, STAT_MULT_PHYS_EVADE);
}

void BattleResolveAttackFacing(void) {
    s32 actorGroup = 0;
    s32 targetGroup = 0;
    s32 flagsDiffer = 0;
    s32 actorSlot = g_CurrentAction->actorSlot;
    s32 actorBitMask = 1 << actorSlot;
    s32 targetSlot = g_CurrentAction->targetSlot;
    s32 targetBitMask = 1 << targetSlot;
    s32 prevFacingReversedMask;
    s32 facingReversedMask;
    s32 flipActor;
    s32 i;

    // Branchless calculation of a mask if the actor's facing is reversed, 0 otherwise
    facingReversedMask = actorBitMask & -((g_BattleState.combatant[actorSlot].stateFlags & UNIT_FACING_REVERSED) != 0);
    if (g_BattleState.combatant[targetSlot].stateFlags & UNIT_FACING_REVERSED) {
        facingReversedMask |= targetBitMask;
    }
    prevFacingReversedMask = facingReversedMask;

    for (i = 0; i < NUM_ZONES; i++) {
        if (g_BattleData.unitZoneMask[i] & actorBitMask) {
            actorGroup = i;
        }
        if (g_BattleData.unitZoneMask[i] & targetBitMask) {
            targetGroup = i;
        }
    }

    if (actorGroup == 1) {
        flipActor = 0;

        switch (targetGroup) {
        case 0:
            flipActor = 1;
            /* fallthrough */
        case 2:
            if (facingReversedMask & actorBitMask) {
                flipActor ^= 1;
            }
            if (flipActor) {
                facingReversedMask ^= actorBitMask;
            }
            break;
        }
    }

    if (actorBitMask & facingReversedMask) {
        flagsDiffer ^= 1;
    }
    if (targetBitMask & facingReversedMask) {
        flagsDiffer ^= 1;
    }

    if ((actorGroup != targetGroup) && (flagsDiffer == 0)) {
        facingReversedMask ^= targetBitMask;
        g_CurrentAction->facingFlags |= FACING_BACK_ATTACK;
    }

    // Store only the changed bits back to facingReversedMask
    facingReversedMask ^= prevFacingReversedMask;
    if (facingReversedMask & actorBitMask) {
        g_BattleState.combatant[g_CurrentAction->actorSlot].stateFlags ^= UNIT_FACING_REVERSED;
    }
    if (facingReversedMask & targetBitMask) {
        g_CurrentAction->facingFlags |= FACING_TURN_TARGET;
    }
}

static void BattleApplyTargetFacing(void) {
    if (g_CurrentAction->facingFlags & FACING_TURN_TARGET) {
        g_BattleState.combatant[g_CurrentAction->targetSlot].stateFlags ^= UNIT_FACING_REVERSED;
    }
}

// Fury subtracts a truncated 30% penalty below the automatic hit threshold.
static s32 BattleApplyFuryHitChanceReduction(s32 hitChance) {
    if ((hitChance < HIT_CHANCE_AUTO) && (g_CurrentAction->attackerStatus & STATUS_FURY)) {
        hitChance -= (hitChance * 3) / 10;
    }
    return hitChance;
}

static s32 BattleUnitIsOnPartyTeam(s32 unitSlot) {
    s32 status = g_BattleState.combatant[unitSlot].status;
    s32 count = unitSlot < START_ENEMY;

    if (status & STATUS_CONFUSE) {
        count++;
    }
    if (status & STATUS_MANIPULATE) {
        count++;
    }

    return count & 1;
}

// Rolls for each of the enemy's four items whose rate has the given kind (ITEM_RATE_STEAL or ITEM_RATE_DROP)
// until one is successful, with a chance of (rate * rateScale / 256 + 1) / 64. Returns ITEM_NONE if none is
u16 BattlePickEnemyItem(SceneEnemy* enemyArg, s32 rateKind, s32 guaranteed, s32 rateScale) {
    SceneEnemy* enemy = enemyArg; // the original has this copy too, it orders the first moves
    u16 itemId = ITEM_NONE;
    s32 i;

    for (i = 0; i < LEN(enemy->dropItemIDs); i++) {
        s32 chance;

        if ((enemy->dropItemRates[i] & ~0x3F) != rateKind) {
            continue;
        }

        chance = enemy->dropItemRates[i] & 0x3F;
        if (guaranteed) {
            chance = 256;
        } else {
            chance = chance * rateScale / 256;
        }

        if (chance >= (SysGetRandomByteFromTable() & 0x3F)) {
            itemId = enemy->dropItemIDs[i];
            break;
        }
    }
    return itemId;
}

void BattleAddStringToDisplay(s32 unitSlot, s32 textId, s32 delay, u16* args) {
    s32 msgId = BattleAddMessageToStringBuffer(SysGetKernBattleTextById(textId), args);
    BattleActionQueueAdd(unitSlot, QUEUE_ENTRY_MESSAGE, delay, BATTLE_STRING(msgId));
}

void BattleQueueMessage(s32 stringId) { BattleActionQueueAdd(BATTLE_UNIT_NONE, QUEUE_ENTRY_MESSAGE, 1, stringId); }

void BattleQueueShowStatus(s32 unitSlot) { BattleActionQueueAdd(unitSlot, QUEUE_ENTRY_SHOW_STATUS, 0, 0); }

// A quarter of the HP or less is left
static s32 BattleUnitIsNearDeath(s32 unitSlot) {
    return g_BattleState.combatant[unitSlot].curHP <= g_BattleState.combatant[unitSlot].maxHP / 4;
}

void BattleQueueEffect(s32 unitSlot, s32 animId, s32 actionId, s32 attackEffectId, s32 param, s32 flags,
                       s32 statusMask) {
    BattleActionQueueEntry* action;
    BattleQueueTargetEntry* target;

    action = BattleActionQueueAlloc();
    target = BattleQueueTargetAlloc();
    action->type = QUEUE_ENTRY_ACTION;
    action->cameraId = CAM_SCRIPT_IDLE;
    action->actorSlot = unitSlot;
    action->animId = animId;
    action->cmdIndex = actionId;
    action->attackEffectId = attackEffectId;
    action->reserved4 = 0;
    action->param = param;

    target->targetSlot = unitSlot;
    target->sourceSlot = unitSlot;
    target->hurtAnimId = ANIM_NO_REACTION;
    target->flags = flags;
    target->targetStatus = statusMask;
    BattleEndQueueTargets();
}

// Returns the index of an attack in the scene's list
s32 BattleGetSceneAttackIndex(s32 attackId) {
    s32 i;
    u16* p;

    for (i = 0, p = g_BattleWork.attackIDs; i < LEN(g_BattleWork.attackIDs); i++) {
        if (*p == attackId) {
            break;
        }
        p++;
    }
    if (i == LEN(g_BattleWork.attackIDs)) {
        SysSetEngineErrorCode(BATTLE_ERROR_NO_ATTACK);
    }
    return i;
}

// Applies the stat multiplier for the given value and returns it
// statIndex: BattleStatMultIndex
static s32 BattleApplyStatMult(s32 unitSlot, s32 value, s32 statIndex) {
    s32 mult = g_BattleWork.turn[unitSlot].statMults[statIndex];

    return value + ((value * mult) / 100);
}

// Adds deltaPct to each stat multiplier in statMask (1 << BattleStatMultIndex), up to +-100
static void BattleAddStatMult(s32 unitSlot, s32 deltaPct, s32 statMask) {
    s32 i;

    for (i = 0; i < NUM_STAT_MULTS; i++) {
        if ((statMask >> i) & 1) {
            s32 value = g_BattleWork.turn[unitSlot].statMults[i] + deltaPct;

            if (value > 100) {
                value = 100;
            }
            if (value < -100) {
                value = -100;
            }
            g_BattleWork.turn[unitSlot].statMults[i] = value;
        }
    }
}

// There are rows only in the normal, preemptive and back attack setups
static u32 BattleCanChangeRow(void) {
    u32 result = 0;

    switch (g_BattleWork.encounterType) {
    case SETUP_DEFAULT:
    case SETUP_PREEMPTIVE:
    case SETUP_BACK_ATTACK:
        result = 1;
    }
    return result;
}

// Keep each order number until dispatch so later actions in this tier can still run.
void BattleCancelQueuedActions(s32 unitSlot, s32 minPriority) {
    s32 i;

    for (i = 0; i < LEN(g_BattleWork.actionQueue); i++) {
        if (g_BattleWork.actionQueue[i].unitSlot == unitSlot) {
            u8 priority = g_BattleWork.actionQueue[i].priority;
            if (priority != PRIORITY_EMPTY && priority >= minPriority) {
                g_BattleWork.actionQueue[i].unitSlot = ACTION_CANCELED_SLOT;
            }
        }
    }
}

// Battle AI interpreter

static u16 BattleScriptReadU16(void) {
    s32 value;

    value = g_BattleScript[g_BattleScriptVm->pc++];
    value |= g_BattleScript[g_BattleScriptVm->pc++] << 8;

    return value;
}

// Finds the memory of a script address and returns the bit offset in it.
// For example, 0x2008 reads g_BattleState.lastActionRelIndex at byte 1,
// and 0x4160 reads the unit's curHP at byte 0x2C (0x4000 + 0x2C * 8).
static s32 BattleScriptResolveAddr(s32 unitSlot, s32 bitAddress, void** base) {
    if (bitAddress < SCRIPT_ADDR_BATTLE) {
        *base = &g_BattleState.scriptUnitVars[unitSlot];
    } else if (bitAddress < SCRIPT_ADDR_UNIT) {
        *base = &g_BattleState;
        bitAddress -= SCRIPT_ADDR_BATTLE;
    } else {
        *base = &g_BattleState.combatant[unitSlot];
        bitAddress -= SCRIPT_ADDR_UNIT;
    }
    return bitAddress;
}

// Only WIDTH_BIT uses the low three address bits. Wider accesses select the containing byte, halfword or word.
void BattleOpcodeWriteVal(s32 unitSlot, s32 width, s32 bitAddress, s32 value) {
    void* base;
    s32 bitOffset;
    u8 bitMask;
    u8* bytes;
    u16* halfwords;

    bitOffset = BattleScriptResolveAddr(unitSlot, bitAddress, &base);
    switch (width) {
    case WIDTH_BIT:
        bytes = (u8*)base;
        bytes += bitOffset >> 3;
        bitMask = 1 << (bitOffset & 7);

        // Clear the bit before setting it
        *bytes = *bytes & ~bitMask;
        if (value != 0) {
            *bytes |= bitMask;
        }
        break;
    case WIDTH_BYTE:
        bytes = (u8*)base;
        bytes += bitOffset / 8;
        *bytes = value;
        break;
    case WIDTH_HALF:
        halfwords = (u16*)base;
        halfwords += bitOffset / 16;
        *halfwords = value;
        break;
    case WIDTH_WORD:
        base = (u32*)base + (bitOffset / 32);
        *((u32*)base) = value;
        break;
    }
}

// WIDTH_WORD reads all 32 bits here. The top byte is lost if the result goes onto the operand stack.
s32 BattleOpcodeReadVal(s32 unitSlot, s32 width, s32 bitAddress) {
    s32 result;
    void* base;
    s32 bitOffset;
    u8* bytes;
    u16* halfwords;
    u32* words;

    bitOffset = BattleScriptResolveAddr(unitSlot, bitAddress, &base);
    switch (width) {
    case WIDTH_BIT:
        bytes = (u8*)base;
        result = (bytes[bitOffset >> 3] >> (bitOffset & 7)) & 1;
        break;
    case WIDTH_BYTE:
        bytes = (u8*)base;
        result = bytes[bitOffset >> 3];
        break;
    case WIDTH_HALF:
        halfwords = (u16*)base;
        result = halfwords[bitOffset >> 4];
        break;
    case WIDTH_WORD:
        words = (u32*)base;
        result = words[bitOffset >> 5];
        break;
    }
    return result;
}

// Push `value` onto the operand stack, least significant byte
// first, so that it lies there big-endian. The cases deliberately fall through so that each one
// pushes one fewer byte than the last.
// 3 bytes for WIDTH_WORD, 2 for WIDTH_HALF, otherwise 1.
static void BattleOpcodePushToStack(s32 widthType, u32 value) {
    switch (widthType) {
    case WIDTH_WORD:
        g_BattleScriptVm->stack[--g_BattleScriptVm->sp] = value;
        value >>= 8;
    case WIDTH_HALF:
        g_BattleScriptVm->stack[--g_BattleScriptVm->sp] = value;
        value >>= 8;
    case WIDTH_BYTE:
    case WIDTH_BIT:
        g_BattleScriptVm->stack[--g_BattleScriptVm->sp] = value;
    }
}

// The stack grows downward. Pushing a set in reverse leaves the header at sp, then a 16-bit mask,
// then one value per set bit in ascending unit order. A scalar has one value and no stored mask.
void BattleOpcodeStoreVal(s32 header) {
    s32 kind = header >> 4;
    s32 width = header & 0xF;
    s32 i;

    switch (kind) {
    case OPERAND_VALUE:
        BattleOpcodePushToStack(width, g_BattleScriptVm->operandValues[0][0]);
        break;
    case OPERAND_ADDRESS:
        BattleOpcodePushToStack(WIDTH_HALF, g_BattleScriptVm->operandValues[0][0]);
        break;
    case OPERAND_SET:
        for (i = LEN(g_BattleScriptVm->operandValues[0]); i > 0; --i) {
            if ((g_BattleScriptVm->operandMask[0] >> (i - 1)) & 1) {
                BattleOpcodePushToStack(width, g_BattleScriptVm->operandValues[0][i - 1]);
            }
        }
        BattleOpcodePushToStack(WIDTH_HALF, g_BattleScriptVm->operandMask[0]);
        break;
    }

    g_BattleScriptVm->sp--;
    g_BattleScriptVm->stack[g_BattleScriptVm->sp] = header;
}

// Pop a big-endian value off the operand stack. The inverse of
// BattleOpcodePushToStack, and likewise falls through so each case consumes one byte;
// 3 bytes for WIDTH_WORD, 2 for WIDTH_HALF, otherwise 1.
static s32 BattleOpcodePopFromStack(s32 widthType) {
    s32 value = 0;
    u8 byte;

    switch (widthType) {
    case WIDTH_WORD:
        value = g_BattleScriptVm->stack[g_BattleScriptVm->sp++];
    case WIDTH_HALF:
        byte = g_BattleScriptVm->stack[g_BattleScriptVm->sp++];
        value <<= 8;
        value |= byte;
    case WIDTH_BYTE:
    case WIDTH_BIT:
        byte = g_BattleScriptVm->stack[g_BattleScriptVm->sp++];
        value <<= 8;
        value |= byte;
    }
    return value;
}

// Pop into one operand row and return its header. Scalars fill every slot so a scalar and a set
// can be compared slot by slot. Reading a set leaves all slots outside its mask untouched.
s32 BattleOpcodeLoadVal(s32 row) {
    s32 header = g_BattleScriptVm->stack[g_BattleScriptVm->sp++];
    s32 scalar;
    s32 kind;
    s32 width;
    s32 i;

    kind = header >> 4;
    width = header & 0xF;

    g_BattleScriptVm->operandKind[row] = kind;
    g_BattleScriptVm->operandWidth[row] = width;

    switch (kind) {
    case OPERAND_VALUE:
        g_BattleScriptVm->operandMask[row] = ALL_UNITS_MASK;
        scalar = BattleOpcodePopFromStack(width);
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleScriptVm->operandValues[row][i] = scalar;
        }
        break;
    case OPERAND_ADDRESS:
        g_BattleScriptVm->operandValues[row][0] = BattleOpcodePopFromStack(WIDTH_HALF);
        break;
    case OPERAND_SET:
        g_BattleScriptVm->operandMask[row] = BattleOpcodePopFromStack(WIDTH_HALF);
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_BattleScriptVm->operandMask[row] >> i) & 1) {
                g_BattleScriptVm->operandValues[row][i] = BattleOpcodePopFromStack(width);
            }
        }
        break;
    }
    return header;
}

// Evaluate the operand on top of the operand stack without consuming it: run the
// normal operand fetch, then rewind the stack pointer to where it started so
// the operand bytes it popped stay available to the next read.
static s32 BattleOpcodeLoadValWithoutPop(s32 row) {
    s32 sp = g_BattleScriptVm->sp;
    s32 result = BattleOpcodeLoadVal(row);

    g_BattleScriptVm->sp = sp;
    return result;
}

u32 BattleOpcodeMakeMath(s32 leftSlot, s32 rightSlot) {
    s32 a = g_BattleScriptVm->operandValues[0][leftSlot];
    s32 b = g_BattleScriptVm->operandValues[1][rightSlot];
    u32 result = 0;

    switch (g_BattleScriptVm->opcode) {
    case SCRIPT_OP_ADD:
        result = a + b;
        break;
    case SCRIPT_OP_SUB:
        result = a - b;
        break;
    case SCRIPT_OP_MUL:
        result = a * b;
        break;
    case SCRIPT_OP_DIV:
        result = (u32)a / (u32)b;
        break;
    case SCRIPT_OP_MOD:
        result = (u32)a % (u32)b;
        break;
    case SCRIPT_OP_AND:
        result = a & b;
        break;
    case SCRIPT_OP_OR:
        result = a | b;
        break;
    case SCRIPT_OP_NOT:
        result = ~a;
        break;
    }
    return result;
}

static s32 BattleScriptCompare(s32 leftSlot, s32 rightSlot) {
    u32 a = g_BattleScriptVm->operandValues[0][leftSlot];
    u32 b = g_BattleScriptVm->operandValues[1][rightSlot];
    s32 result = 0;

    switch (g_BattleScriptVm->opcode) {
    case SCRIPT_OP_EQ:
        if (a == b) {
            result = 1;
        }
        break;
    case SCRIPT_OP_NE:
        if (a != b) {
            result = 1;
        }
        break;
    case SCRIPT_OP_GE:
        if (a >= b) {
            result = 1;
        }
        break;
    case SCRIPT_OP_LE:
        if (a <= b) {
            result = 1;
        }
        break;
    case SCRIPT_OP_GT:
        if (a > b) {
            result = 1;
        }
        break;
    case SCRIPT_OP_LT:
        if (a < b) {
            result = 1;
        }
        break;
    }

    return result;
}

static s32 BattleOpcodeValueConvertToBool(s32 row) {
    u16 mask = g_BattleScriptVm->operandMask[row];
    u16 nonzeroMask = 0;
    s32 unitSlot;

    for (unitSlot = 0; unitSlot < LEN(g_BattleScriptVm->operandValues[row]); unitSlot++) {
        if (((mask >> unitSlot) & 1) && (g_BattleScriptVm->operandValues[row][unitSlot] != 0)) {
            nonzeroMask |= 1 << unitSlot;
        }
    }

    return nonzeroMask != 0;
}

// Jumps and stores take the first selected unit's value, or zero for an empty set. Boolean operators
// instead test whether any selected unit has a nonzero value. Opcode 83 also needs to know which form it popped.
static s32 BattleScriptCollapseSet(s32 row) {
    s32 unitSlot;
    s32 firstValue;
    s32 mask;
    s32 wasSet = 0;

    if (g_BattleScriptVm->operandKind[row] == OPERAND_SET) {
        firstValue = 0;
        mask = g_BattleScriptVm->operandMask[row];
        for (unitSlot = 0; unitSlot < NUM_BATTLE_ACTOR; unitSlot++) {
            if ((mask >> unitSlot) & 1) {
                firstValue = g_BattleScriptVm->operandValues[row][unitSlot];
                break;
            }
        }
        g_BattleScriptVm->operandMask[row] = ALL_UNITS_MASK;
        for (unitSlot = 0; unitSlot < NUM_BATTLE_ACTOR; unitSlot++) {
            g_BattleScriptVm->operandValues[row][unitSlot] = firstValue;
        }
        wasSet = 1;
    }
    return wasSet;
}

static void BattleQueueOpcodeAction(s16 unitSlot, s16 cmdIndex, s16 attackIndex);

static s32 BattleGetAttackMpCost(s32 attackId);
static void BattleScriptCopySavemapByte(s32 isWrite, s32 index);
static s32 BattleOpcodeCountActiveBits(u16 mask);
static AttackData* BattleGetAttackData(s32 id);

// Run a script until opcode 0x73. The high nibble selects an instruction
// group. A scalar applies to every unit. A set carries one value per
// selected unit. Comparing sets produces a mask of matches.
void BattleOpcodeCycle(s32 unitSlot, u8* script, s32 presetIdx) {
    struct {
        u8* format;
        s32 args[17];
    } debug;

    u8 buffer[0x100]; // unused stack space for opcode A0. The game reads the format and arguments but never prints.
    s32 storeWidth;
    s32 fieldAddress;
    s32 unitMask;
    s32 done;
    u8 messageByte;
    s32 extraBytes;
    s32 bitAddress;
    s32 header;
    s32 matchingUnits;
    s32 i;
    s32 j;

    done = 0;
    g_BattleScript = script;

    // the VM state reuses the scratchpad that g_CurrentAction points to
    g_BattleScriptVm = &((BattleScratch*)g_CurrentAction)->script;

    g_BattleScriptVm->unitSlot = unitSlot;
    g_BattleScriptVm->pc = 0;
    g_BattleScriptVm->sp = LEN(g_BattleScriptVm->stack);

    while (!done) {
        g_BattleScriptVm->opcode = g_BattleScript[g_BattleScriptVm->pc++];
        g_BattleScriptVm->opcodeParam = g_BattleScriptVm->opcode & 0xF; // width, op filter, subop selector
        g_BattleScriptVm->opcodeGroup = g_BattleScriptVm->opcode >> 4;

        switch (g_BattleScriptVm->opcodeGroup) {
        case 0: // 0W aaaa: Pushes value at address aaaa with a width of W
            bitAddress = BattleScriptReadU16();
            if (bitAddress >= SCRIPT_ADDR_UNIT) {
                // BattleUnit field: push it for every unit as a set
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    g_BattleScriptVm->operandValues[0][i] =
                        BattleOpcodeReadVal(i, g_BattleScriptVm->opcode, bitAddress);
                }
                g_BattleScriptVm->operandMask[0] = ALL_UNITS_MASK;
                BattleOpcodeStoreVal(g_BattleScriptVm->opcodeParam + (OPERAND_SET << 4));
            } else {
                s32 value = BattleOpcodeReadVal(g_BattleScriptVm->unitSlot, g_BattleScriptVm->opcode, bitAddress);
                g_BattleScriptVm->operandValues[0][0] = value;
                BattleOpcodeStoreVal(g_BattleScriptVm->opcode);
            }
            break;

        case 1: // 1W aaaa: Pushes address aaaa with a width of W
            g_BattleScriptVm->operandValues[0][0] = BattleScriptReadU16();
            BattleOpcodeStoreVal(g_BattleScriptVm->opcode);
            break;

        case 2: // Invalid opcode; does nothing
            break;

        case 3: // 3X: math on the top two values (X = 7 is unary)
            g_BattleScriptVm->operandWidth[1] = WIDTH_BIT;
            g_BattleScriptVm->operandKind[1] = OPERAND_VALUE;
            g_BattleScriptVm->operandMask[1] = ALL_UNITS_MASK;

            if (g_BattleScriptVm->opcodeParam != 7) {
                BattleOpcodeLoadVal(1);
            }

            BattleOpcodeLoadVal(0);

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if (((g_BattleScriptVm->operandMask[0] & g_BattleScriptVm->operandMask[1]) >> i) & 1) {
                    g_BattleScriptVm->operandValues[0][i] = BattleOpcodeMakeMath(i, i);
                }
            }

            header = g_BattleScriptVm->operandWidth[0];
            if (header < g_BattleScriptVm->operandWidth[1]) {
                header = g_BattleScriptVm->operandWidth[1];
            }

            if (g_BattleScriptVm->operandKind[0] != OPERAND_VALUE ||
                g_BattleScriptVm->operandKind[1] != OPERAND_VALUE) {
                header |= OPERAND_SET << 4;
                g_BattleScriptVm->operandMask[0] &= g_BattleScriptVm->operandMask[1];
            }
            BattleOpcodeStoreVal(header);
            break;

        case 4: // 4X: Two scalars give a truth value. A comparison involving a set gives a mask of matching units.
            matchingUnits = 0;
            BattleOpcodeLoadVal(1);
            BattleOpcodeLoadVal(0);

            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                s32 mask = g_BattleScriptVm->operandMask[0] & g_BattleScriptVm->operandMask[1];
                if (((mask >> i) & 1) && BattleScriptCompare(i, i)) {
                    matchingUnits |= 1 << i;
                }
            }

            if (g_BattleScriptVm->operandKind[0] == OPERAND_VALUE &&
                g_BattleScriptVm->operandKind[1] == OPERAND_VALUE) {
                g_BattleScriptVm->operandValues[0][0] = matchingUnits != 0;
                BattleOpcodeStoreVal(WIDTH_BIT);
            } else {
                g_BattleScriptVm->operandValues[0][0] = matchingUnits;
                BattleOpcodeStoreVal(WIDTH_HALF);
            }
            break;

        case 5: // 5X: boolean logic on top one or two values (depending on operation)
            switch (g_BattleScriptVm->opcodeParam) {
            case 0: // logical AND
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);

                g_BattleScriptVm->operandValues[0][0] =
                    BattleOpcodeValueConvertToBool(1) & BattleOpcodeValueConvertToBool(0);
                BattleOpcodeStoreVal(WIDTH_BIT);
                break;
            case 1: // logical OR
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);

                g_BattleScriptVm->operandValues[0][0] =
                    BattleOpcodeValueConvertToBool(1) | BattleOpcodeValueConvertToBool(0);
                BattleOpcodeStoreVal(WIDTH_BIT);
                break;
            case 2: // logical NOT
                BattleOpcodeLoadVal(0);

                g_BattleScriptVm->operandValues[0][0] = BattleOpcodeValueConvertToBool(0) == 0;
                BattleOpcodeStoreVal(WIDTH_BIT);
                break;
            }
            break;

        case 6: // 60 b, 61 bb, 62 bbb: push a 1, 2, or 3 byte constant
            extraBytes = 0;
            g_BattleScriptVm->operandValues[0][0] = 0;
            switch (g_BattleScriptVm->opcodeParam) {
            case 2:
                extraBytes = 1;
                g_BattleScriptVm->operandValues[0][0] = g_BattleScript[g_BattleScriptVm->pc + 2] << 16;
            case 1:
                extraBytes++;
                g_BattleScriptVm->operandValues[0][0] |= g_BattleScript[g_BattleScriptVm->pc + 1] << 8;
            case 0:
                g_BattleScriptVm->operandValues[0][0] |= g_BattleScript[g_BattleScriptVm->pc];
                g_BattleScriptVm->pc += 1 + extraBytes;
                BattleOpcodeStoreVal(g_BattleOpcodeConstHeaders[extraBytes]);
                break;
            }
            break;

        case 7: // 7x: logic flow subops
            switch (g_BattleScriptVm->opcodeParam) {
            case 0: { // 70 aaaa: pop a value, jump if it is 0
                s32 jumpOffset = BattleScriptReadU16();
                BattleOpcodeLoadVal(0);
                BattleScriptCollapseSet(0);
                if (g_BattleScriptVm->operandValues[0][0] == 0) {
                    g_BattleScriptVm->pc = jumpOffset;
                }
                break;
            }
            case 1: { // 71 aaaa: pop a value, jump if it differs from the next one, which stays
                s32 jumpOffset = BattleScriptReadU16();
                BattleOpcodeLoadVal(1);
                BattleScriptCollapseSet(1);
                BattleOpcodeLoadValWithoutPop(0);
                BattleScriptCollapseSet(0);
                if (g_BattleScriptVm->operandValues[0][0] != g_BattleScriptVm->operandValues[1][0]) {
                    g_BattleScriptVm->pc = jumpOffset;
                }
                break;
            }
            case 2: // 72 aaaa: unconditional jump
                g_BattleScriptVm->pc = BattleScriptReadU16();
                break;
            case 3: // 73: break/end script
                done = 1;
                break;
            case 4: // 74: pop value
                BattleOpcodeLoadVal(0);
                break;
            case 5: // 75: the party member runs the AI script of another character from now on
                BattleOpcodeLoadVal(0);
                if (presetIdx >= 0) {
                    BattleSetPartyScriptOverride(presetIdx, g_BattleScriptVm->operandValues[0][0]);
                }
                break;
            }
            break;

        case 8: // 8X: unit selection, random numbers and MP cost
            // Example of targeting the living opponents with the least HP, including ties
            // 12 70 20   push the address of scriptTargetMask (0x2070)
            // 02 A0 20   read scriptOpponentAliveMask (0x20A0)
            // 03 60 41   read curHP (0x4160) for every slot
            // 80 85 90   filter by the mask, select the minimum HP, store the resulting mask
            switch (g_BattleScriptVm->opcodeParam) {
            case 0: // 80: Restrict a set to the units in a mask (does nothing when the top value is an address)
                BattleOpcodeLoadValWithoutPop(0);
                if (g_BattleScriptVm->operandKind[0] != OPERAND_ADDRESS) {
                    s32 header = BattleOpcodeLoadVal(0);
                    BattleOpcodeLoadVal(1);
                    g_BattleScriptVm->operandMask[0] &= g_BattleScriptVm->operandValues[1][0];
                    BattleOpcodeStoreVal(header);
                }
                break;
            case 2: // 82: Push one random set bit from a mask
                BattleOpcodeLoadVal(0);
                g_BattleScriptVm->operandValues[0][0] =
                    (u16)BattleOpcodeGetRndBit(g_BattleScriptVm->operandValues[0][0]);
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            case 1: // 81: Push a random u16
                g_BattleScriptVm->operandValues[0][0] = BattleGetRndU16();
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            case 3: { // 83: Count the units in a mask; if the operand is a set, take the first unit's value instead
                s32 header = WIDTH_BYTE;
                BattleOpcodeLoadVal(0);
                if (BattleScriptCollapseSet(0)) {
                    header = g_BattleScriptVm->operandWidth[0];
                } else {
                    s32 count = BattleOpcodeCountActiveBits(g_BattleScriptVm->operandValues[0][0] & ALL_UNITS_MASK);
                    g_BattleScriptVm->operandValues[0][0] = count;
                }
                BattleOpcodeStoreVal(header);
                break;
            }
            case 4: { // 84: Mask of the units holding the maximum value (ties included)
                u32 max = 0;
                s32 maxMask = 0;
                s32 candidateSlot;

                BattleOpcodeLoadVal(0);

                for (candidateSlot = 0; candidateSlot < NUM_BATTLE_ACTOR; candidateSlot++) {
                    if ((g_BattleScriptVm->operandMask[0] >> candidateSlot) & 1) {
                        if (g_BattleScriptVm->operandValues[0][candidateSlot] == max) {
                            maxMask |= 1 << candidateSlot;
                        } else if (max < g_BattleScriptVm->operandValues[0][candidateSlot]) {
                            max = g_BattleScriptVm->operandValues[0][candidateSlot];
                            maxMask = 1 << candidateSlot;
                        }
                    }
                }

                g_BattleScriptVm->operandValues[0][0] = (u16)maxMask;
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            }
            case 5: {               // 85: Mask of the units holding the minimum value (ties included)
                u32 min = 0xFFFFFF; // the largest value in the stack
                s32 minMask = 0;
                s32 candidateSlot;

                BattleOpcodeLoadVal(0);

                for (candidateSlot = 0; candidateSlot < NUM_BATTLE_ACTOR; candidateSlot++) {
                    if ((g_BattleScriptVm->operandMask[0] >> candidateSlot) & 1) {
                        if (g_BattleScriptVm->operandValues[0][candidateSlot] == min) {
                            minMask |= 1 << candidateSlot;
                        } else if (g_BattleScriptVm->operandValues[0][candidateSlot] < min) {
                            min = g_BattleScriptVm->operandValues[0][candidateSlot];
                            minMask = 1 << candidateSlot;
                        }
                    }
                }

                g_BattleScriptVm->operandValues[0][0] = (u16)minMask;
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            }
            case 6: // 86: MP cost of attack ID n
                BattleOpcodeLoadVal(0);
                g_BattleScriptVm->operandValues[0][0] = BattleGetAttackMpCost(g_BattleScriptVm->operandValues[0][0]);
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            case 7: // 87: 1 << n
                BattleOpcodeLoadVal(0);
                g_BattleScriptVm->operandValues[0][0] = 1 << g_BattleScriptVm->operandValues[0][0];
                BattleOpcodeStoreVal(WIDTH_HALF);
                break;
            }
            break;

        case 9: // 9x: stores, actions and messages
            switch (g_BattleScriptVm->opcodeParam) {
            case 0: // 90: Pop the value, then the destination address and its access width.
                BattleOpcodeLoadVal(0);
                BattleScriptCollapseSet(0);
                BattleOpcodeLoadVal(1);

                storeWidth = g_BattleScriptVm->operandWidth[1];

                if (g_BattleScriptVm->operandValues[1][0] >= SCRIPT_ADDR_UNIT) {
                    // A unit field needs a third operand, the address of the mask of units to update.
                    // Preserve the destination before popping that address into the same row.
                    fieldAddress = g_BattleScriptVm->operandValues[1][0];
                    BattleOpcodeLoadVal(1);

                    unitMask = BattleOpcodeReadVal(g_BattleScriptVm->unitSlot, g_BattleScriptVm->operandWidth[1],
                                                   g_BattleScriptVm->operandValues[1][0]);

                    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                        if ((1 << i) & unitMask) {
                            BattleOpcodeWriteVal(i, storeWidth, fieldAddress, g_BattleScriptVm->operandValues[0][0]);
                        }
                    }
                } else {
                    s32 value = g_BattleScriptVm->operandValues[0][0];
                    BattleOpcodeWriteVal(g_BattleScriptVm->unitSlot, storeWidth, g_BattleScriptVm->operandValues[1][0],
                                         value);
                }
                break;
            case 1: // 91: Pop a value
                BattleOpcodeLoadVal(0);
                break;
            case 2: { // 92: Queue an action (command and attack from the two operands) for the script's own unit
                s32 actorSlot;

                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);

                actorSlot = SysGetHighestBitNumber(g_BattleState.scriptSelfMask);
                BattleQueueOpcodeAction(actorSlot, g_BattleScriptVm->operandValues[0][0],
                                        g_BattleScriptVm->operandValues[1][0]);
                break;
            }
            case 3: { // 93: Queue a command to show the inline message, then skip past the string
                s32 msgId =
                    BattleAddMessageToStringBuffer(&g_BattleScript[g_BattleScriptVm->pc], g_BattleState.messageArgs);

                BattleQueueOpcodeAction(g_BattleScriptVm->unitSlot, CMD_SHOW_MESSAGE, BATTLE_STRING(msgId));
                while ((messageByte = g_BattleScript[g_BattleScriptVm->pc++]) != TEXT_END) {
                    // these control codes are followed by 2 operand bytes
                    if (messageByte >= BATTLE_MSG_ARG_START && messageByte <= BATTLE_MSG_ARG_END) {
                        g_BattleScriptVm->pc += 2;
                    }
                }
                break;
            }
            case 4: // 94: Copy HP, MP, status and turn state from the first unit in one mask to the units in another
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);

                for (j = 0; j < NUM_BATTLE_ACTOR; j++) {
                    if (g_BattleScriptVm->operandValues[1][0] & (1 << j)) {
                        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                            if (g_BattleScriptVm->operandValues[0][0] & (1 << i)) {
                                BattleTransferUnitState(i, j);
                            }
                        }
                        break;
                    }
                }
                break;
            case 5: // 95: Copy a byte between a battle-wide variable and save memory bank 1
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);
                BattleScriptCopySavemapByte(g_BattleScriptVm->operandValues[0][0],
                                            g_BattleScriptVm->operandValues[1][0]);
                break;
            case 6: // 96: Elemental check for the units in a mask
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);
                BattleScriptCheckAffinity(g_BattleScriptVm->operandValues[0][0], g_BattleScriptVm->operandValues[1][0],
                                          0);
                break;
            }
            break;

        case 10: // Ax: debug
            switch (g_BattleScriptVm->opcodeParam) {
            case 0: { // A0 n "format": debug print; pops its n arguments and prints nothing
                s32 argCount = g_BattleScript[g_BattleScriptVm->pc++];
                debug.format = &g_BattleScript[g_BattleScriptVm->pc];

                while (g_BattleScript[g_BattleScriptVm->pc++] != 0) {
                }

                for (i = 0; i < argCount; i++) {
                    BattleOpcodeLoadVal(0);
                    BattleScriptCollapseSet(0);
                    debug.args[i] = g_BattleScriptVm->operandValues[0][0];
                }
                break;
            }
            case 1: // A1: Pop two values
                BattleOpcodeLoadVal(1);
                BattleOpcodeLoadVal(0);
                break;
            }
            break;
        }
    }
}

void BattleInitScriptContext(s32 unitSlot, s32 priority, s32 scriptArg) {
    s32 opponentAliveMask;
    s32 opponentDeadMask;
    s32 allyAliveMask;
    s32 allyDeadMask;
    s32 activeOpponents;
    s32 activeAllies;
    s32 swapTmp;

    g_BattleScriptActionPriority = priority;
    g_BattleScriptArg = scriptArg;

    if (unitSlot < 0) {
        return;
    }

    // Masks default to the enemy's perspective (opponents = party, allies = enemies)
    activeOpponents = g_BattleState.playerUnitMask & g_BattleData.longRangeTargetMask;
    activeAllies = g_BattleState.enemyUnitMask & g_BattleData.longRangeTargetMask;

    opponentAliveMask = activeOpponents & ~g_BattleData.downedActors;
    opponentDeadMask = activeOpponents & g_BattleData.downedActors;
    allyAliveMask = activeAllies & ~g_BattleData.downedActors;
    allyDeadMask = activeAllies & g_BattleData.downedActors;

    // Swap to the party's perspective when the actor is on the party team
    if (BattleUnitIsOnPartyTeam(unitSlot)) {
        swapTmp = opponentAliveMask;
        opponentAliveMask = allyAliveMask;
        allyAliveMask = swapTmp;

        swapTmp = opponentDeadMask;
        opponentDeadMask = allyDeadMask;
        allyDeadMask = swapTmp;
    }

    opponentAliveMask &= ~g_BattleWork.petrifiedMask;

    g_BattleState.scriptSelfMask = 1 << unitSlot;
    g_BattleState.scriptAllyAliveMask = allyAliveMask;
    g_BattleState.scriptAllyDeadMask = allyDeadMask;
    g_BattleState.scriptOpponentDeadMask = opponentDeadMask;
    g_BattleState.scriptOpponentAliveMask = opponentAliveMask;
    g_BattleState.scriptTargetMask = opponentAliveMask;

    g_BattleState.allUnitsMask = g_BattleData.unitPresentMask & g_BattleState.presentMask;
    g_BattleState.partyGil = Savemap.gil;
}

static void BattleQueueOpcodeAction(s16 unitSlot, s16 cmdIndex, s16 attackIndex) {
    BattleActionEntry action;
    u8 categories[] = {CMD_SUMMON, CMD_ENEMY_SKILL};
    u8 categoryBases[] = {SUMMON_START, ENEMY_SKILL_START};
    u32 i;
    u16 mask;

    for (i = 0; i < LEN(categories); i++) {
        if (cmdIndex == categories[i]) {
            attackIndex -= categoryBases[i];
        }
    }
    if (cmdIndex == CMD_ENEMY_ATTACK) {
        attackIndex = BattleGetSceneAttackIndex(attackIndex);
    }

    // The script may have replaced the initial living-opponent mask. Capture its choice when queuing the action.
    mask = g_BattleState.scriptTargetMask;
    g_BattleState.combatant[unitSlot].attackMask = mask;
    action.priority = g_BattleScriptActionPriority;
    action.unitSlot = unitSlot;
    action.cmdIndex = cmdIndex;
    action.attackIndex = attackIndex;
    action.targetMask = mask;
    BattleScheduleAction(&action);
}

static s32 BattleGetAttackMpCost(s32 attackId) {
    s32 mp = 0;

    if (attackId < 0xFFFF) {
        AttackData* data = BattleGetAttackData(attackId);
        if (data) {
            mp = data->mpCost;
        }
    }
    return mp;
}

static void BattleScriptCopySavemapByte(s32 isWrite, s32 index) {
    switch (isWrite) {
    case 0:
        g_BattleState.memoryBankValue = Savemap.memory_bank_1[index];
        return;
    case 1:
        Savemap.memory_bank_1[index] = g_BattleState.memoryBankValue;
        return;
    }
}

// successorSlot takes the place of sourceSlot, like the next form of a boss
void BattleTransferUnitState(s32 successorSlot, s32 sourceSlot) {
    s32 i;

    g_BattleWork.turn[sourceSlot].successorSlot = successorSlot;
    g_BattleWork.turn[sourceSlot].statusProtectionMask |= STATUS_DEATH;

    g_BattleState.combatant[successorSlot].curHP = g_BattleState.combatant[sourceSlot].curHP;
    g_BattleState.combatant[successorSlot].curMP = g_BattleState.combatant[sourceSlot].curMP;
    g_BattleState.combatant[successorSlot].status = g_BattleState.combatant[sourceSlot].status;
    g_BattleState.combatant[successorSlot].prevStatus = g_BattleState.combatant[sourceSlot].prevStatus;

    g_BattleWork.turn[successorSlot].hpChangeRate = g_BattleWork.turn[sourceSlot].hpChangeRate;
    g_BattleWork.turn[successorSlot].reflectsLeft = g_BattleWork.turn[sourceSlot].reflectsLeft;
    g_BattleWork.turn[successorSlot].miscFlags = g_BattleWork.turn[sourceSlot].miscFlags;

    for (i = 0; i < NUM_STATUS_TIMERS; ++i) {
        g_BattleWork.turn[successorSlot].statusTimers[i] = g_BattleWork.turn[sourceSlot].statusTimers[i];
    }

    for (i = 0; i < NUM_STAT_MULTS; ++i) {
        g_BattleWork.turn[successorSlot].statMults[i] = g_BattleWork.turn[sourceSlot].statMults[i];
    }

    BattleUnitCalcSpeed(successorSlot);
    BattleQueueShowStatus(successorSlot);
}

// The kernel's table holds the ids below LIMIT_START
static AttackData* BattleGetAttackData(s32 id) {
    AttackData* attack;
    s32 i;

    attack = NULL;
    if (id < SCENE_ATTACK_START) {
        attack = &g_AttackTable[id];
    } else {
        for (i = 0; i < LEN(g_BattleWork.attackIDs); i++) {
            if (g_BattleWork.attackIDs[i] == id) {
                attack = &g_BattleWork.attacks[i];
                break;
            }
        }
    }
    return attack;
}

// Random choices. The script opcode that selects a bit draws from the set bits of its mask.
static u8 BattleGetRndByte(void) { return SysGetRandomByteFromTable(); }

u16 BattleGetRndU16(void) { return SysRandomTwoBytes(); }

// 1..100, but 100 only if all 16 random bits are set
static s32 BattleGetRndPercent(void) { return ((BattleGetRndU16() * 99) / 0xFFFF) + 1; }

// unused
static s32 BattleApplyRndVariance(s32 value) { return (value * (BattleGetRndByte() + 4096 - 255)) >> 12; }

static s32 BattleOpcodeCountActiveBits(u16 mask) {
    s32 count = 0;

    while (mask != 0) {
        if (mask & 1) {
            count++;
        }
        mask >>= 1;
    }
    return count;
}

// Returns the value of a randomly selected set bit in mask
s32 BattleOpcodeGetRndBit(u16 mask) {
    u16 bit = 0;

    // Count the set bits in mask
    s32 n = BattleOpcodeCountActiveBits(mask);
    if (n != 0) {
        // Get a random index within the range of set bits
        n = BattleGetRndByte() % n;

        // Loop through each bit of mask until we find the random one
        for (bit = 1; bit != 0; bit <<= 1) {
            // Count down on each set bit, stop at the chosen one
            if (mask & bit && --n < 0) {
                break;
            }
        }
    }
    return bit;
}
