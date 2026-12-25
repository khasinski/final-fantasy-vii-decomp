//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#undef BOX

extern u16 g_BattleFlags; // bit 0 stops the ATB gauges
extern s32 g_BattleMessageTimer;
extern s16 g_BattleSelectableMask;
#define ATB_LIMIT_INCREMENT 0x400 // when a Limit has become ready
#define LIMIT_FILL_INCREMENT 0x400
// Messages of BattleBannerSetMessage
#define BATTLE_TEXT_DEFEAT 8
// g_BattleImpactSfxId and g_BattleImpactEffectId, both -1 if none
typedef struct {
    s32 sfxId;
    s32 effectId;
} BattleImpactIds;

void SysMenuInitBattleResult(void);
void BattleQueuePendingAction();
void BattleSyncActiveCharHpMp(void);
static void BattleTurnOrderAdd(s32 unitSlot);
static void BattleEnableLimitToPlayerWithSpeed();
static void BattleResultsMain(void);
static void BattleInitMain(void);
static void BattleAddUnitReservedItem(s16 unitSlot, s16 itemId);
static void BattleReleaseUnitReservedItems();
static void BattleProcessIncomingItems(void);
static u16 BattleAddSaturated(u16 a, u16 b);
static void BattleUpdateUnitMasks(void);
static void BattleActionQueueReset(void);
static void BattleActionQueueAdd(s32 actorSlot, s32 type, s32 animId, s32 cmdIndex, s32 attackEffectId, s32 cameraId);
static void BattleUpdateActionQueue(void);
s32 SysGetRandomByteFromTable(void); // returns a u8, but with that type the callers here would mask it again
s32 SysRandomTwoBytes(void);

s32 g_BattleLimitFillOff = 0;
u8 g_BattleTurnFlags[4] = {0, 0, 84, 32}; // unused
u8 g_BattleTurnOrder[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
u8 g_BattleSpecialTurns[4] = {255, 255, 255, 255}; // only BattleSpecialTurnGetFirst reads it
// NUM_BATTLE_COMMANDS for each party slot
u8 g_BattleCommandLayouts[48] = {
    CMD_ATTACK, CMD_MAGIC, CMD_SUMMON, CMD_ITEM, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, //
    CMD_ATTACK, CMD_MAGIC, CMD_SUMMON, CMD_ITEM, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, //
    CMD_ATTACK, CMD_MAGIC, CMD_SUMMON, CMD_ITEM, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
s32 g_BattleIncomingItemReadIdx = 0;
s32 g_BattleIncomingItemWriteIdx = 0;
s32 g_EnemyAttackWeights[NUM_ENEMY_ATTACKS] = {3, 2, 1, 1};
static u8 g_BattleMagicCounts[4];
static u8 g_BattleSummonCounts[4];
static s16 g_BattleIncomingItemQueue[8];
static BattleReservedItem g_BattleReservedItems[8];
static s32 s_BattleItemWork[5]; // unused
static s16 g_BattleActionQueueIndex;
static s16 g_BattleActionQueueTargIndex;
static s16 g_BattleImpactCount;
static s32 g_BattleImpactSfxId;
static s32 g_BattleImpactEffectId;
static s32 g_BattleActionMultiTarget;
static s32 g_BattleActionListIndex; // position in the magic menu
BattleState g_BattleState;
u16 g_BattleAtbPaused;
s32 g_BattleHitFlags; // BattleHitFlags
s32 g_BattleMessageTimer;
BattleImpactData g_BattleImpacts[32];
BattleQueueTargetEntry g_BattleQueueTargets[32];
s16 g_BattleCurrentUnit;
s16 g_BattleSelectableMask; // never read
s32 g_BattleMessageId;
u16 g_BattleFlags; // bit 0 stops the ATB gauges
BattleData g_BattleData;
s32 g_BattleMessageUnit;
BattleAttackInfo g_BattleAttackInfo;
BattleItemEntry g_BattleItemList[MAX_INVENTORY_COUNT];
void BattleBannerDraw(OT_TYPE* ot, s16 id, u8 command, u8 actionId, s32 unused);

void BATTLE_Main(void) {
    s32 i;
    s32 events;
    BattleUnit* unit;

    g_BattleMode.flags = 0;
    g_BattleOpeningCamera = g_BattleSceneId;
    BattleInitMain();
    BattleActionQueueReset();
    BattleNormalStartSeq();
    while (g_BattleState.cycleFlags == 0) {
        for (i = 0; i < NUM_UNIT_SLOTS; i++) {
            g_BattleState.units[i].events = 0;
        }
        BattleUpdateActionQueue();
        BattleQueue1Execute();
        if (g_BattleCurrentUnit >= 0) {
            BattleReleaseUnitReservedItems(g_BattleCurrentUnit);
            BattleUpdateUnitMasks();
        }
        for (i = 0; i < NUM_UNIT_SLOTS; i++) {
            unit = &g_BattleState.units[i];
            events = unit->events;
            if (events & UNIT_EVENT_STOPPED) {
                g_BattleMessageId = BATTLE_TEXT_STOPPED;
                g_BattleMessageUnit = i;
                unit->status |= UNIT_STOPPED;
            }
            if (events & UNIT_EVENT_DIED) {
                unit->atbGauge = 0;
                unit->limitBar = 0;
                unit->status &= ~UNIT_ACTION_QUEUED;
                unit->status &= ~UNIT_STOPPED;
                BattleReleaseUnitReservedItems((s16)i);
                BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_DIED, 0);
                g_BattleMessageId = -1;
            }
            if (events & UNIT_EVENT_ACTED) {
                if (unit->status & UNIT_STOPPED) {
                    unit->atbGauge = 0xFF00;
                } else {
                    unit->atbGauge = 0;
                }
            }
            if (events & UNIT_EVENT_USED_LIMIT) {
                unit->limitBar = 0;
                unit->limitBarUI = 0;
                BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_RESET_LIMIT, 0);
            }
        }
        for (i = 0; i < NUM_PARTY; i++) {
            if (g_BattleData.limitReadyMask & g_UnitBits[i]) {
                g_BattleState.units[i].limitBar = 0;
            }
            g_BattleState.units[i].limitBarUI = g_BattleState.units[i].limitBar;
        }
        if (!(g_BattleData.unitPresentMask & PARTY_TEAM_MASK)) {
            g_BattleState.cycleFlags |= BATTLE_END_DEFEAT | BATTLE_END_SIDE_GONE;
        } else if (!(g_BattleData.unitPresentMask & ENEMY_TEAM_MASK)) {
            g_BattleState.cycleFlags |= BATTLE_END_SIDE_GONE;
        }
        BattleSyncActiveCharHpMp();
    }
    BattleResultsMain();
    g_GameState = GAMESTATE_FIELD;
}

// Called at every VSync
void BattleUpdateAtbGauges(void) {
    s32 i;
    u16 increment;
    u16 gauge;
    BattleUnit* unit;
    ActiveCharacterData* character;

    if (g_BattlePhase != BATTLE_PHASE_RUNNING && g_BattlePhase != BATTLE_PHASE_ENDED) {
        return;
    }
    BattleProcessEventQueue(EVENT_QUEUE_VSYNC);
    if (!(g_BattleFlags & 1)) {
        g_BattleAtbPaused &= ~1;
        for (i = 0; i < NUM_UNIT_SLOTS; i++) {
            if (!(g_UnitBits[i] & g_BattleData.unitPresentMask)) {
                continue;
            }
            unit = &g_BattleState.units[i];
            if (unit->atbGauge == ATB_FULL || (unit->status & UNIT_STOPPED)) {
                continue;
            }
            increment = unit->atbIncrement;
            if (unit->limitSpeedFlag & 1) {
                increment = ATB_LIMIT_INCREMENT;
            }
            unit->atbGauge = BattleAddSaturated(unit->atbGauge, increment);
            if (unit->atbGauge == ATB_FULL && g_BattleState.cycleFlags == 0) {
                if (i >= START_ENEMY) {
                    BattleQueuePendingAction((s16)i, 0, 0, 0, 0, 0);
                } else {
                    BattleTurnOrderAdd(i);
                }
                unit->limitSpeedFlag &= ~1;
            }
        }
    } else {
        g_BattleAtbPaused |= 1;
    }
    if (g_BattleLimitFillOff == 0) {
        for (i = 0; i < NUM_PARTY; i++) {
            character = &g_ActiveCharacters[i];
            if (character->limitGauge < g_BattleState.units[i].limitBarUI) {
                gauge = character->limitGauge;
                gauge += LIMIT_FILL_INCREMENT;
                if (gauge < character->limitGauge) {
                    gauge = 0xFFFF;
                    if (g_BattleState.cycleFlags == 0) {
                        BattleEnableLimitToPlayerWithSpeed(i);
                    }
                } else if (g_BattleState.units[i].limitBarUI < gauge) {
                    gauge = g_BattleState.units[i].limitBarUI;
                }
                character->limitGauge = gauge;
            }
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        character = &g_ActiveCharacters[i];
        character->atbGauge = g_BattleState.units[i].atbGauge;
    }
    BattleProcessIncomingItems();
}

// Counts down Stop and picks the idle animations of the party
void BattleUpdateUnits(void) {
    s32 i;
    s32 nearDeath;
    u16 animId;
    BattleUnit* unit;
    ActiveCharacterData* character;

    BattleProcessEventQueue(EVENT_QUEUE_FRAME);
    g_BattleData.stoppedMask = 0;
    for (i = 0; i < NUM_UNIT_SLOTS; i++) {
        unit = &g_BattleState.units[i];
        if (unit->status & UNIT_STOPPED) {
            g_BattleData.stoppedMask |= g_UnitBits[i];
            if (--unit->stopTimer == 0) {
                unit->status &= ~UNIT_STOPPED;
            }
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        unit = &g_BattleState.units[i];
        character = &g_ActiveCharacters[i];
        animId = unit->animId;
        nearDeath = character->hp * 4;
        nearDeath = nearDeath < character->maxHp;
        if (character->hp == 0) {
            animId = ANIM_DEAD;
        } else if (animId == ANIM_READY) {
            if (nearDeath) {
                animId = ANIM_READY_NEAR_DEATH;
            }
        } else if (animId == ANIM_IDLE && nearDeath) {
            animId = ANIM_NEAR_DEATH;
        }
        g_BattleData.actors[i].idleAnimId = animId;
    }
}

// Unused
static void BattleQueueLimit(s32 unitSlot, s32 attackIndex) {
    BattlePendingAction* action = &g_BattleState.pending.actions[g_BattleState.pending.writeIdx];

    action->unitSlot = unitSlot;
    action->queue = PENDING_LIMIT;
    action->cmdIndex = CMD_LIMIT;
    action->attackIndex = attackIndex;
    action->targetMask = 0;
    action->multiTarget = 0;
    g_BattleState.units[(s16)unitSlot].backRow = 0;
    g_BattleState.pending.writeIdx = (g_BattleState.pending.writeIdx + 1) & (NUM_PENDING_ACTIONS - 1);
}

void BattleQueuePendingAction(unitSlot, cmdIndex, attackIndex, targetMask, multiTarget, menuIndex)
s16 unitSlot;
s16 cmdIndex;
s16 attackIndex;
s16 targetMask;
u16 multiTarget;
u16 menuIndex;
{
    BattlePendingAction* action = &g_BattleState.pending.actions[g_BattleState.pending.writeIdx];

    action->queue = cmdIndex != CMD_LIMIT;
    action->unitSlot = unitSlot;
    action->cmdIndex = cmdIndex;
    action->attackIndex = attackIndex;
    action->targetMask = targetMask;
    action->multiTarget = multiTarget;
    action->menuIndex = menuIndex;
    g_BattleState.units[unitSlot].backRow = 0;
    g_BattleState.pending.writeIdx = (g_BattleState.pending.writeIdx + 1) & (NUM_PENDING_ACTIONS - 1);
    if (unitSlot < NUM_PARTY && cmdIndex != CMD_DEFEND) {
        BattleQueueEvent(EVENT_QUEUE_FRAME, unitSlot, FRAME_EVENT_ACTION_QUEUED, 0);
    }
    if (cmdIndex == CMD_ITEM) {
        BattleAddUnitReservedItem(unitSlot, attackIndex);
    }
    BattleTurnOrderRemove(unitSlot);
}

void BattleSyncActiveCharHpMp(void) {
    s32 i;
    ActiveCharacterData* character;

    for (i = 0; i < NUM_PARTY; i++) {
        character = &g_ActiveCharacters[i];
        character->hp = g_BattleState.units[i].curHP;
        character->maxHp = g_BattleState.units[i].maxHP;
        character->mp = g_BattleState.units[i].curMP;
        character->maxMp = g_BattleState.units[i].maxMP;
    }
}

// Appends a value to a list whose free entries are 0xFF
static void BattleListAdd(u8 value, u8* list, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        if (list[i] == 0xFF) {
            list[i] = value;
            return;
        }
    }
}

static void BattleListRemove(u8 value, u8* list, s32 count) {
    s32 i;
    s32 j;

    for (i = 0; i < count; i++) {
        if (list[i] == value) {
            for (j = i; j < count - 1; j++) {
                list[j] = list[j + 1];
                if (list[j] == 0xFF) {
                    return;
                }
            }
            return;
        }
    }
}

static void BattleTurnOrderAdd(s32 unitSlot) { BattleListAdd(unitSlot, g_BattleTurnOrder, LEN(g_BattleTurnOrder)); }

// Limit takes the place of Attack
static void BattleEnableLimitToPlayerWithSpeed(unitSlot)
u8 unitSlot;
{
    s32 i = 0;
    s32 from = CMD_ATTACK;
    s32 to = CMD_LIMIT;
    ActiveCharCommandMenu* command;

    for (; i < 4; i++) {
        command = &g_ActiveCharacters[unitSlot].commandMenu[i];
        if (command->id == from) {
            command->id = to;
            command->targetFlags = g_KernelData.commands[CMD_LIMIT].targetFlags;
            command->initialCursorAction = g_KernelData.commands[CMD_LIMIT].initialCursorAction;
            command->menuOptionFlags = 0;
        }
    }
    g_BattleData.limitReadyMask |= g_UnitBits[unitSlot];
    g_BattleState.units[unitSlot].limitSpeedFlag |= 1;
}

void BattleTurnOrderRemove(s32 unitSlot) { BattleListRemove(unitSlot, g_BattleTurnOrder, LEN(g_BattleTurnOrder)); }

void BattleDisableLimitForPlayer(unitSlot)
u8 unitSlot;
{
    s32 i = 0;
    s32 from = CMD_LIMIT;
    s32 to = CMD_ATTACK;
    ActiveCharCommandMenu* command;

    for (; i < 4; i++) {
        command = &g_ActiveCharacters[unitSlot].commandMenu[i];
        if (command->id == from) {
            command->id = to;
            command->targetFlags = g_KernelData.commands[CMD_ATTACK].targetFlags;
            command->initialCursorAction = g_KernelData.commands[CMD_ATTACK].initialCursorAction;
            command->menuOptionFlags = 0;
        }
    }
    g_BattleState.units[unitSlot].limitSpeedFlag &= ~1;
}

s16 BattleTurnOrderGetFirst(void) {
    s16 first = -1;

    if (g_BattleTurnOrder[0] != 0xFF) {
        first = g_BattleTurnOrder[0];
    }
    return first;
}

// Unused
static s16 BattleSpecialTurnGetFirst(void) {
    s16 first = -1;

    if (g_BattleSpecialTurns[0] != 0xFF) {
        first = g_BattleSpecialTurns[0] | 0x100;
    }
    return first;
}

void BattleTurnOrderPass(void) {
    u8 unitSlot = g_BattleTurnOrder[0];
    if (unitSlot != 0xFF) {
        BattleTurnOrderRemove(unitSlot);
        BattleTurnOrderAdd(unitSlot);
    }
}

void BattleUnusedNop(void) {}

// Shows how the battle ended, hands out the rewards and saves the party
static void BattleResultsMain(void) {
    s32 i;
    s32 j;
    s32 frames;
    s32 numItems = 0;
    s16 enemyId;
    u16 itemId;
    u32 backRow;

    g_BattleRewards.exp = 0;
    g_BattleRewards.ap = 0;
    g_BattleRewards.gil = 0;
    for (i = 0; i < NUM_PARTY; i++) {
        BattleTurnOrderRemove(i);
    }
    if (g_BattleState.cycleFlags & BATTLE_END_DEFEAT) {
        BattleBannerSetMessage(BATTLE_TEXT_DEFEAT);
        frames = 30;
        g_BattleMode.flags |= BATTLE_LOST;
    } else {
        for (i = 0; i < NUM_PARTY; i++) {
            g_BattleState.units[i].animId = ANIM_VICTORY;
        }
        frames = 45;
        g_BattleVictoryPending = 1;
    }
    for (i = 0; i < frames; i++) {
        BattleActionQueueReset();
        BattleQueue1Execute();
        for (j = 0; j < NUM_PARTY; j++) {
            BattleReleaseUnitReservedItems(j);
        }
    }
    for (i = 0; i < 20; i++) {
        BattleActionQueueReset();
        if (i == 0) {
            BattleActionQueueAdd(-1, QUEUE_ENTRY_FADE_OUT, -1, -1, -1, -1);
            BattleActionQueueAdd(-1, QUEUE_ENTRY_END, -1, -1, -1, -1);
        }
        BattleQueue1Execute();
    }
    BattleBannerSetMessage(-1);

    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        BattleItemEntry* item = &g_BattleItemList[i];

        Savemap.inventory[i] = INV_EMPTY;
        if (item->id != ITEM_NONE) {
            Savemap.inventory[i] = INV_ID(item->id) | (INV_STACK(item->count) & ~0x1FF);
        }
    }

    for (i = 0; i < LEN(g_BattleRewards.items); i++) {
        g_BattleRewards.items[i].id = -1;
    }
    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleData.activeEncounter.formation[i].enemyTypeIndex != -1) {
            enemyId =
                g_BattleData.activeEncounter.enemyModelIDs[g_BattleData.activeEncounter.formation[i].enemyTypeIndex];
            if (SysGetRandomByteFromTable() < 0x40) {
                itemId = KERNEL_FIELD(enemies, enemyId, dropItem);
            } else {
                itemId = ITEM_NONE;
            }
            g_BattleRewards.exp += KERNEL_FIELD(enemies, enemyId, exp);
            g_BattleRewards.gil += KERNEL_FIELD(enemies, enemyId, gil);
            g_BattleRewards.ap += KERNEL_FIELD(enemies, enemyId, ap);
            if (itemId != ITEM_NONE) {
                s32 k;

                for (k = 0; k < numItems; k++) {
                    if (g_BattleRewards.items[k].id == itemId) {
                        g_BattleRewards.items[k].quantity++;
                        break;
                    }
                }
                if (k == numItems) {
                    g_BattleRewards.items[numItems].id = itemId;
                    g_BattleRewards.items[numItems].quantity = 1;
                    numItems++;
                }
            }
        }
    }

    for (i = 0; i < NUM_PARTY; i++) {
        CharacterLevelData* level = &g_BattleRewards.levels[i];
        s32 exp = Savemap.party[i].exp;

        level->xp = exp;
        level->xpNextLevel = g_LevelUpExp[i] - exp;
        level->levelProgressBar = level->xp * LEVEL_BAR_WIDTH / g_LevelUpExp[i];
        if (!(g_BattleState.units[i].status & UNIT_DEAD)) {
            g_ResultsExpGained[i] = g_BattleRewards.exp;
        } else {
            g_ResultsExpGained[i] = 0;
        }
        g_ResultsExpFraction[i] = 0;
        g_ResultsExpCounted[i] = 0;
        g_ResultsExpStart[i] = level->xp;
        Savemap.party[i].exp += g_ResultsExpGained[i];
    }

    for (i = 0; i < NUM_PARTY; i++) {
        BattleUnit* unit = &g_BattleState.units[i];

        for (j = 0; j < NUM_CHARACTERS; j++) {
            if (unit->actorId == Savemap.party[j].char_id) {
                SavePartyMember* member = &Savemap.party[j];

                member->hp = unit->curHP;
                member->mp = unit->curMP;
                member->limit_charge = unit->limitBar >> 8;
                backRow = unit->status >> 1;
                backRow &= 1;
                member->status_flags =
                    (g_BattleData.limitReadyMask & g_UnitBits[i]) ? ~(backRow | SAVED_LIMIT_READY) : ~backRow;
                break;
            }
        }
    }

    if (g_BattleState.cycleFlags & BATTLE_END_DEFEAT) {
        g_VSyncRenderMode = VSYNC_RENDER_NONE;
    } else {
        SysMenuInitBattleResult();
        g_VSyncRenderMode = VSYNC_RENDER_BATTLE_RESULT;
    }
}

static void BattleInitCommandMenu(s32 unitSlot) {
    s32 i;
    u8 cmd;

    for (i = 0; i < NUM_BATTLE_COMMANDS; i++) {
        ActiveCharacterData* character = &g_ActiveCharacters[unitSlot];

        cmd = g_BattleCommandLayouts[(unitSlot % NUM_PARTY) * NUM_BATTLE_COMMANDS + i];
        if (cmd != CMD_NONE) {
            character->numCommandColumns = i / 4 + 1;
        }
        if (cmd == CMD_MAGIC) {
            if (g_BattleMagicCounts[unitSlot] == 0) {
                cmd = CMD_NONE;
            }
        } else if (cmd == CMD_SUMMON) {
            if (g_BattleSummonCounts[unitSlot] == 0) {
                cmd = CMD_NONE;
            }
        } else if (cmd == CMD_ATTACK) {
            if (g_BattleData.limitReadyMask & g_UnitBits[unitSlot]) {
                cmd = CMD_LIMIT;
            }
        }
        character->commandMenu[i].id = cmd;
        character->commandMenu[i].targetFlags = g_KernelData.commands[cmd].targetFlags;
        character->commandMenu[i].initialCursorAction = g_KernelData.commands[cmd].initialCursorAction;
        if (cmd == CMD_NONE) {
            character->commandMenu[i].menuOptionFlags = MENU_OPTION_EMPTY | MENU_OPTION_DISABLED;
        } else {
            character->commandMenu[i].menuOptionFlags = 0;
        }
    }
}

// The menu shows the spells in the rows given by their records and leaves out the empty rows.
// Summons follow in pairs.
static void BattleInitMagicMenu(s32 unitSlot, MagicRecord* menu) {
    u8 grid[8][24];
    u8 known[SUMMON_END];
    s32 i;
    s32 j;
    s32 k;
    s32 slot;
    s32 numSummons;
    s32 charId;
    u8* magic;

    charId = g_BattleData.actors[unitSlot].charId;
    g_BattleMagicCounts[unitSlot] = 0;
    g_BattleSummonCounts[unitSlot] = 0;
    for (i = 0; i < SUMMON_END; i++) {
        menu[i].id = SPELL_NONE;
        known[i] = SPELL_NONE;
    }
    magic = g_KernelData.characters[charId].weaponMagic;
    for (i = 0; i < 8; i++) {
        if (magic[i] != SPELL_NONE) {
            known[magic[i]] = magic[i];
        }
    }
    magic = g_KernelData.characters[charId].armorMagic;
    for (i = 0; i < 8; i++) {
        if (magic[i] != SPELL_NONE) {
            known[magic[i]] = magic[i];
        }
    }

    for (i = 0; i < 8; i++) {
        for (j = 23; j >= 0; j--) {
            grid[i][j] = SPELL_NONE;
        }
    }
    for (i = 0; i < NUM_MAGICS; i++) {
        u8 pos = KERNEL_FIELD(attacks, i, menuPos);

        grid[pos >> 5][pos & 0x1F] = i;
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 24; j++) {
            if (grid[i][j] != SPELL_NONE) {
                grid[i][j] = known[grid[i][j]];
            }
        }
    }

    slot = 0;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 24; j += 3) {
            magic = &grid[i][j];
            if (magic[0] != SPELL_NONE || magic[1] != SPELL_NONE || magic[2] != SPELL_NONE) {
                for (k = 0; k < 3; k++) {
                    u8 id = magic[k];

                    menu[slot].menuOptionFlags = MENU_OPTION_EMPTY;
                    menu[slot].id = id;
                    if (id != SPELL_NONE) {
                        menu[slot].targetFlags = KERNEL_FIELD(attacks, id, targetFlags) &
                                                 ~(TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE);
                        menu[slot].mpCost = KERNEL_FIELD(attacks, id, mpCost);
                        menu[slot].allAttacksLeft = 0;
                        menu[slot].quadraAttacksLeft = 0;
                        menu[slot].menuOptionFlags = 0;
                        if (id == ATTACK_ID_THUNDER) {
                            menu[slot].allAttacksLeft = 1;
                            menu[slot].menuOptionFlags = MENU_OPTION_MULTI_TARGET | MENU_OPTION_ALL_TARGETS;
                        }
                        g_BattleMagicCounts[unitSlot]++;
                    }
                    slot++;
                }
            }
        }
    }

    numSummons = 0;
    slot = SUMMON_START;
    for (i = 0; i < NUM_SUMMONS; i++) {
        s32 id = i + SUMMON_START;

        if (known[id] != SPELL_NONE) {
            menu[slot].id = i;
            menu[slot].targetFlags = KERNEL_FIELD(attacks, id, targetFlags);
            menu[slot].mpCost = KERNEL_FIELD(attacks, id, mpCost);
            menu[slot].usesLeft = 1;
            g_BattleSummonCounts[unitSlot]++;
            numSummons++;
        }
        slot++;
        if ((i & 1) && numSummons == 0) {
            slot -= 2;
        }
    }
}

static void BattleInitLimits(s32 charId, s32 level, ActiveCharacterData* character) {
    s32 count = 0;
    s32 i = 0;
    u8 (*limits)[4] = g_KernelData.limits;
    AttackRecord* attacks = g_KernelData.attacks;

    for (; i < 3; i++) {
        u8* limitId = &limits[level + charId * NUM_LIMIT_LEVELS][i];

        character->limits.limitId[i] = *limitId - LIMIT_START;
        character->limits.targetFlags[i] = attacks[*limitId].targetFlags;
        if (*limitId != 0xFF) {
            count++;
        }
    }
    character->limits.activeLimits = count;
}

static void BattleInitMain(void) {
    s32 i;
    s32 j;
    s32 numItems;
    s32 numTypes;
    u32 maxGauge;
    s32 sceneId;

    SysInitRndTablePos();
    BattleEventQueueInit();
    g_BattleMessageId = -1;
    g_BattleMessageTimer = 0;
    BattleBannerSetMessage(g_BattleMessageId);
    g_BattleData.descriptionOffsets = g_KernelData.descriptionOffsets;
    g_BattleVictoryPending = 0;
    g_BattleData.descriptions = g_KernelData.descriptions;
    for (i = 0; i < NUM_UNIT_SLOTS; i++) {
        g_BattleState.units[i].actorId = -1;
    }
    BattleResetReservedItems();
    g_BattleData.unitPresentMask = 0;
    g_BattleData.limitReadyMask = 0;
    g_BattleData.stoppedMask = 0;

    for (i = 0; i < NUM_PARTY; i++) {
        BattleUnit* unit = &g_BattleState.units[i];
        ActiveCharacterData* character = &g_ActiveCharacters[i];
        u8 partyId = Savemap.partyID[i];

        if (partyId != CHAR_EMPTY) {
            for (j = 0; j < NUM_PARTY; j++) {
                SavePartyMember* member = &Savemap.party[j];
                u16 charId = partyId;

                if (member->char_id == charId) {
                    g_BattleData.actors[i].charId = charId;
                    unit->actorId = charId;
                    unit->level = member->level;
                    unit->backRow = ~member->status_flags & SAVED_BACK_ROW;
                    unit->limitSpeedFlag = 0;
                    unit->atbIncrement = member->dexterity << 4;
                    unit->curHP = member->hp;
                    unit->curMP = member->mp;
                    unit->maxHP = member->hp_max;
                    unit->maxMP = member->mp_max;
                    unit->dexterity = member->dexterity;
                    unit->luck = member->luck;
                    unit->atbGauge = 0;
                    unit->status = 0;
                    unit->animId = ANIM_IDLE;
                    unit->physAttack = KERNEL_FIELD(characters, (s16)charId, physAttack);
                    unit->magAttack = KERNEL_FIELD(characters, (s16)charId, magAttack);
                    unit->physDefence = KERNEL_FIELD(characters, (s16)charId, physDefence);
                    unit->magDefence = KERNEL_FIELD(characters, (s16)charId, magDefence);
                    unit->accuracy = KERNEL_FIELD(characters, (s16)charId, accuracy);
                    unit->evade = KERNEL_FIELD(characters, (s16)charId, evade);
                    unit->limitBar = member->limit_charge << 8;
                    if (~member->status_flags & SAVED_LIMIT_READY) {
                        g_BattleData.limitReadyMask |= g_UnitBits[i];
                        unit->limitBar = 0xFFFF;
                    }
                    unit->limitBarUI = unit->limitBar;
                    if (member->hp != 0) {
                        g_BattleData.unitPresentMask |= g_UnitBits[i];
                    } else {
                        unit->status |= UNIT_DEAD;
                    }
                    character->reserved = 0;
                    character->atbGauge = 0;
                    character->limitGauge = unit->limitBar;
                    character->barrierGauge = 0;
                    character->mBarrierGauge = 0;
                    character->limitLevel = member->limit_level;
                    g_BattleData.actors[i].backRow = unit->backRow;
                    if (unit->backRow & 1) {
                        unit->status |= UNIT_BACK_ROW;
                    }
                    BattleInitMagicMenu(i, character->enabledMagic);
                    BattleInitLimits((s16)charId, member->limit_level - 1, character);
                    BattleInitCommandMenu(i);
                    break;
                }
            }
        }
    }

    numItems = 0;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        g_BattleItemList[i].id = ITEM_NONE;
    }
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        u16 entry = Savemap.inventory[i];

        if (entry != INV_EMPTY) {
            u16 itemId = INV_ID(entry);
            u16 count = INV_COUNT(entry);
            BattleItemEntry* item = &g_BattleItemList[numItems];

            numItems++;
            item->id = itemId;
            item->count = count;
            item->targetFlags = KERNEL_FIELD(items, itemId, targetFlags);
            item->restrictionMask = 0;
            DebugPrintf("ITEM %x  id:%d qty:%d\n", entry, itemId, count);
        }
    }

    sceneId = g_BattleSceneId;
    if (sceneId < 0) {
        sceneId = 0;
    }
    sceneId &= NUM_FORMATIONS - 1;
    g_BattleData.activeEncounter = g_KernelData.formations[sceneId];
    numTypes = 0;
    for (i = 0; i < NUM_ENEMY; i++) {
        BattleUnit* unit = &g_BattleState.units[START_ENEMY + i];
        s16 enemyId = g_BattleData.activeEncounter.formation[i].enemyTypeIndex;

        if (enemyId != -1) {
            s32 type;

            for (type = 0; type < numTypes; type++) {
                if (g_BattleData.activeEncounter.enemyModelIDs[type] == enemyId) {
                    break;
                }
            }
            if (numTypes == type) {
                g_BattleData.activeEncounter.enemyModelIDs[type] = enemyId;
                numTypes = type + 1;
            }
            g_BattleData.activeEncounter.formation[i].enemyTypeIndex = type;
            g_BattleData.unitPresentMask |= g_UnitBits[START_ENEMY + i];
            unit->actorId = enemyId;
            unit->backRow = 0;
            unit->atbGauge = 0;
            unit->atbIncrement = KERNEL_FIELD(enemies, enemyId, dexterity) << 4;
            unit->curHP = unit->maxHP = KERNEL_FIELD(enemies, enemyId, hp);
            unit->curMP = unit->maxMP = KERNEL_FIELD(enemies, enemyId, mp);
            unit->physAttack = KERNEL_FIELD(enemies, enemyId, physAttack);
            unit->magAttack = KERNEL_FIELD(enemies, enemyId, magAttack);
            unit->accuracy = 100;
            unit->physDefence = KERNEL_FIELD(enemies, enemyId, physDefence);
            unit->magDefence = KERNEL_FIELD(enemies, enemyId, magDefence);
            unit->evade = KERNEL_FIELD(enemies, enemyId, evade);
            unit->dexterity = KERNEL_FIELD(enemies, enemyId, dexterity);
            unit->luck = KERNEL_FIELD(enemies, enemyId, luck);
            unit->level = KERNEL_FIELD(enemies, enemyId, level);
        }
    }

    // Random gauges, moved so that the fullest one starts at 0xC000
    maxGauge = 0;
    for (i = 0; i < NUM_UNIT_SLOTS; i++) {
        g_BattleState.units[i].atbGauge = 0;
        if (g_BattleData.unitPresentMask & g_UnitBits[i]) {
            g_BattleState.units[i].atbGauge = (u32)(SysRandomTwoBytes() & 0xFFFF) >> 1;
            if (maxGauge < g_BattleState.units[i].atbGauge) {
                maxGauge = g_BattleState.units[i].atbGauge;
            }
        }
    }
    for (i = 0; i < NUM_UNIT_SLOTS; i++) {
        if (g_BattleData.unitPresentMask & g_UnitBits[i]) {
            s32 gauge = g_BattleState.units[i].atbGauge + 0xC000;

            gauge -= maxGauge;
            g_BattleState.units[i].atbGauge = gauge;
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_ActiveCharacters[i].atbGauge = g_BattleState.units[i].atbGauge;
    }
    BattleUpdateUnitMasks();
    BattleSyncActiveCharHpMp();
    g_BattleAtbPaused = 0;
    g_BattleFlags = 0;
}

void BattleResetReservedItems(void) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        g_BattleReservedItems[i].unitSlot = -1;
        g_BattleReservedItems[i].itemId = -1;
    }
}

static void BattleRemoveReservedItem(s16 itemId) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        if (g_BattleReservedItems[i].itemId == itemId) {
            g_BattleReservedItems[i].unitSlot = -1;
            g_BattleReservedItems[i].itemId = -1;
            return;
        }
    }
}

static void BattleAddUnitReservedItem(s16 unitSlot, s16 itemId) {
    s32 i;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        if (g_BattleReservedItems[i].itemId == -1) {
            g_BattleReservedItems[i].unitSlot = unitSlot;
            g_BattleReservedItems[i].itemId = itemId;
            return;
        }
    }
}

// Gives back the items that a unit has not used
static void BattleReleaseUnitReservedItems(unitSlot)
s16 unitSlot;
{
    s32 i;
    s16 entry;
    s32 nextIdx;
    s16* dst;

    for (i = 0; i < LEN(g_BattleReservedItems); i++) {
        entry = g_BattleReservedItems[i].itemId;
        if ((entry != -1) && (g_BattleReservedItems[i].unitSlot == unitSlot)) {
            nextIdx = g_BattleIncomingItemWriteIdx + 1;
            dst = &g_BattleIncomingItemQueue[g_BattleIncomingItemWriteIdx];
            g_BattleIncomingItemWriteIdx = nextIdx;
            *dst = entry;
            g_BattleIncomingItemWriteIdx = nextIdx & (LEN(g_BattleIncomingItemQueue) - 1);
            g_BattleReservedItems[i].unitSlot = -1;
            g_BattleReservedItems[i].itemId = -1;
        }
    }
}

// Adds the incoming items to the battle item list: one more of an item already
// listed, otherwise a new entry in the first empty slot
static void BattleProcessIncomingItems(void) {
    s32 i;
    s32 emptySlot;
    s16 itemId;

    while (g_BattleIncomingItemWriteIdx != g_BattleIncomingItemReadIdx) {
        emptySlot = -1;
        itemId = g_BattleIncomingItemQueue[g_BattleIncomingItemReadIdx++];
        for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
            BattleItemEntry* item = &g_BattleItemList[i];

            if (item->id == itemId) {
                if (item->count < MAX_INVENTORY_STACK) {
                    item->count++;
                }
                break;
            }
            if (item->id == ITEM_NONE && emptySlot == -1) {
                emptySlot = i;
            }
        }
        if (i == MAX_INVENTORY_COUNT && emptySlot != -1) {
            BattleItemEntry* item = &g_BattleItemList[emptySlot];

            item->count = 1;
            item->id = itemId;
            item->targetFlags = g_KernelData.items[itemId].targetFlags;
            item->restrictionMask = 0;
        }
        g_BattleIncomingItemReadIdx &= LEN(g_BattleIncomingItemQueue) - 1;
    }
}

static u16 BattleAddSaturated(u16 a, u16 b) {
    a += b;
    if (a < b) {
        a = 0xFFFF;
    }
    return a;
}

// An enemy is in the back row while another one of its column stands in front of it
static void BattleUpdateUnitMasks(void) {
    s32 i;
    s32 j;
    u16 present;
    u16 covered;
    u16 bit;
    u16 column;
    u16 row;

    covered = 0;
    present = g_BattleData.unitPresentMask & PARTY_TEAM_MASK;
    for (i = 0; i < NUM_ENEMY_SLOTS; i++) {
        bit = g_UnitBits[START_ENEMY + i];
        if (bit & g_BattleData.unitPresentMask) {
            present |= bit;
            column = g_BattleData.activeEncounter.formation[i].column;
            row = g_BattleData.activeEncounter.formation[i].row;
            g_BattleState.units[START_ENEMY + i].status &= ~UNIT_BACK_ROW;
            for (j = 0; j < NUM_ENEMY_SLOTS; j++) {
                if ((g_BattleData.unitPresentMask & g_UnitBits[START_ENEMY + j]) &&
                    column == g_BattleData.activeEncounter.formation[j].column &&
                    g_BattleData.activeEncounter.formation[j].row < row) {
                    covered |= bit;
                    g_BattleState.units[START_ENEMY + i].status |= UNIT_BACK_ROW;
                }
            }
        }
    }
    g_BattleData.targetableMask = present;
    g_BattleData.frontMask = present ^ covered;
    g_BattleSelectableMask = present;
}

static s32 BattleOpcodeCountActiveBits(u16 mask) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (mask & 1) {
            count++;
        }
        mask >>= 1;
    }
    return count;
}

static s32 BattleOpcodeGetRndBit(u16 mask) {
    u16 bit;
    s32 n;
    u16 m;

    n = 0;
    bit = 0;
    m = mask;
    while (m != 0) {
        if (m & 1) {
            n++;
        }
        m >>= 1;
    }
    if (n != 0) {
        n = SysGetRandomByteFromTable() % n;
        for (bit = 1; bit != 0; bit <<= 1) {
            if (mask & bit && --n < 0) {
                break;
            }
        }
    }
    return bit;
}

// All units of one side: 1 for the party, 0 for the enemies
#define SET_SIDE_MASK(mask, side)                                                                                      \
    do {                                                                                                               \
        (mask) = PARTY_TEAM_MASK;                                                                                      \
        if (!(side)) {                                                                                                 \
            (mask) = ENEMY_TEAM_MASK;                                                                                  \
        }                                                                                                              \
    } while (0)

// Targets of an action that has none left
static s32 BattleSelectDefaultTargets(u32 targetFlags) {
    s32 otherSide = (targetFlags >> 1) & 1; // TARGET_START_ENEMY_ROW: the side opposite the actor
    s32 side = otherSide;
    u16 mask;

    if (g_BattleCurrentUnit < START_ENEMY) {
        s32 partySide = otherSide ^ 1;

        SET_SIDE_MASK(mask, partySide);
    } else {
        SET_SIDE_MASK(mask, side);
    }
    mask &= g_BattleData.unitPresentMask;
    if (targetFlags & TARGET_MULTIPLE_DEFAULT) {
        if (targetFlags & TARGET_TOGGLE_MULTIPLE) {
            if (SysGetRandomByteFromTable() & 1) {
                mask = BattleOpcodeGetRndBit(mask);
            }
        }
    } else {
        mask = BattleOpcodeGetRndBit(mask);
    }
    return mask;
}

static void BattleActionQueueReset(void) {
    g_BattleActionQueueIndex = 0;
    g_BattleActionQueueTargIndex = 0;
    g_BattleImpactCount = 0;
    g_BattleActionQueue[0].actorSlot = -1;
    g_BattleActionQueue[0].type = QUEUE_ENTRY_END;
}

static void BattleActionQueueAdd(s32 actorSlot, s32 type, s32 animId, s32 cmdIndex, s32 attackEffectId, s32 cameraId) {
    BattleActionQueueEntry* entry = &g_BattleActionQueue[g_BattleActionQueueIndex++];

    entry->actorSlot = actorSlot;
    if (type != QUEUE_ENTRY_END) {
        entry->param = 0;
        entry->cmdIndex = 0;
        entry->cameraId = cameraId;
        entry->type = type;
        switch (type) {
        case QUEUE_ENTRY_FADE_OUT:
            entry->animId = animId;
            entry->targetIndex = 0;
            entry->cmdIndex = cmdIndex;
            entry->attackEffectId = attackEffectId;
            break;
        case QUEUE_ENTRY_ACTION:
            entry->cmdIndex = cmdIndex;
            entry->attackEffectId = attackEffectId;
            entry->animId = animId;
            entry->targetIndex = g_BattleActionQueueTargIndex;
            break;
        }
    }
}

// Queues what a hit shows on its target and changes the HP or MP. The amount is -1 for a miss,
// the target -1 after the last one.
static void BattleApplyHit(s16 unitSlot, s32 amount) {
    BattleQueueTargetEntry* target;
    BattleUnit* unit;
    BattleImpactData* impact;
    u16 animId;
    s32 limitBar;

    target = &g_BattleQueueTargets[g_BattleActionQueueTargIndex++];
    unit = &g_BattleState.units[unitSlot];
    target->targetSlot = unitSlot;
    if (unitSlot < 0) {
        return;
    }
    if (unitSlot < NUM_PARTY) {
        animId = g_BattleData.actors[unitSlot].idleAnimId;
    } else {
        animId = ANIM_IDLE;
    }
    if (g_BattleCurrentUnit == unitSlot || amount == -1 || (g_BattleHitFlags & HIT_HEAL)) {
        target->hurtAnimId = animId;
    } else {
        target->hurtAnimId = ANIM_HURT;
    }
    target->flags = 0;
    if (g_BattleHitFlags & HIT_NO_NUMBER) {
        target->impactIndex = -1;
    } else {
        target->impactIndex = g_BattleImpactCount;
        impact = &g_BattleImpacts[g_BattleImpactCount++];
        impact->damageFlags = 0;
        if (g_BattleHitFlags & HIT_HEAL) {
            impact->damageFlags = DAMAGE_HEAL;
        }
        if (g_BattleHitFlags & HIT_CRITICAL) {
            impact->damageFlags |= DAMAGE_CRITICAL;
        }
        impact->damage = amount;
        impact->impactSfxId = g_BattleImpactSfxId;
        impact->impactEffectId = g_BattleImpactEffectId;
    }
    if (amount <= 0) {
        return;
    }
    if (g_BattleHitFlags & HIT_MP) {
        if (g_BattleHitFlags & HIT_HEAL) {
            unit->curMP += amount;
            if (unit->curMP > unit->maxMP) {
                unit->curMP = unit->maxMP;
            }
        } else {
            unit->curMP -= amount;
            if (unit->curMP <= 0) {
                unit->curMP = 0;
            }
        }
    } else if (g_BattleHitFlags & HIT_HEAL) {
        unit->curHP += amount;
        if (unit->maxHP < unit->curHP) {
            unit->curHP = unit->maxHP;
        }
    } else {
        unit->curHP -= amount;
        if (unit->curHP <= 0) {
            unit->curHP = 0;
            unit->status |= UNIT_DEAD;
            unit->events |= UNIT_EVENT_DIED;
            g_BattleData.unitPresentMask &= ~g_UnitBits[unitSlot];
        }
        if (!(g_BattleAttackInfo.affinity & AFFINITY_NULLIFY)) {
            if (g_BattleAttackInfo.elements & (1 << ELEMENT_STOP)) {
                unit->stopTimer = STOP_DURATION;
                unit->events |= UNIT_EVENT_STOPPED;
            }
        }
        if (unitSlot < NUM_PARTY && g_BattleCurrentUnit >= START_ENEMY) {
            limitBar = unit->limitBar;
            limitBar += amount * 200;
            if (limitBar > 0xFFFF) {
                limitBar = 0xFFFF;
            }
            unit->limitBar = limitBar;
        }
    }
}

// Takes the MP of an attack from its user and counts down the uses that are left
// Bug: MENU_OPTION_DISABLED goes into targetFlags, not menuOptionFlags, and for magic it is set while uses are left
// instead of after the last one
static void BattlePayAttackCost(s32 unitSlot, s32 attackId, s32 cmd) {
    s16 mp = g_BattleState.units[unitSlot].curMP;
    MagicRecord* magic = g_ActiveCharacters[unitSlot].enabledMagic;
    s32 idx = g_BattleActionListIndex;
    s32 start;

    switch (cmd) {
    case CMD_MAGIC:
        start = MAGIC_START;
        if (g_BattleActionMultiTarget) {
            if (magic[idx].allAttacksLeft != 0) {
                if (--magic[idx].allAttacksLeft != 0) {
                    magic[idx].targetFlags |= MENU_OPTION_DISABLED;
                }
            }
        }
        break;
    case CMD_SUMMON:
        start = SUMMON_START;
        if (magic[idx + start].usesLeft != 0) {
            if (--magic[idx + start].usesLeft == 0) {
                magic[idx + start].targetFlags |= MENU_OPTION_DISABLED;
            }
        }
        break;
    case CMD_ENEMY_SKILL:
        start = ENEMY_SKILL_START;
        break;
    case CMD_LIMIT:
        start = LIMIT_START;
        break;
    case CMD_ENEMY_ATTACK:
        start = ENEMY_ATTACK_START;
        break;
    default:
        return;
    }
    mp -= magic[idx + start].mpCost;
    if (mp < 0) {
        mp = 0;
    }
    g_BattleState.units[unitSlot].curMP = mp;
}

static void BattleExecuteAction(BattlePendingAction* action) {
    BattleUnit* unit;
    u16 unitSlot;
    s16 cameraId;
    s16 power;
    s16 formula;
    s32 damage;
    s16 cmd;
    s16 id;
    s16 attackIndex;
    u16 targets;
    u16 unitMask;
    s32 animId;
    s32 attackEffectId;
    s32 enemyId;
    s32 numTargets;
    s32 i;
    s32 total;

    cameraId = -1;
    id = 0;
    power = 16;
    animId = ANIM_ATTACK;
    formula = FORMULA_PHYSICAL;
    BattleProcessEventQueue(EVENT_QUEUE_FRAME);
    attackEffectId = 0;
    // Cast forces cc1 to share a single base pointer for both stores
    ((BattleImpactIds*)&g_BattleImpactSfxId)->sfxId = -1;
    ((BattleImpactIds*)&g_BattleImpactSfxId)->effectId = -1;
    g_BattleAttackInfo.targetFlags = 0;
    g_BattleAttackInfo.elements = 0;
    g_BattleAttackInfo.affinity = 0;
    g_BattleHitFlags = 0;
    enemyId = -1;
    if (action->unitSlot >= START_ENEMY) {
        action->attackIndex = 0;
        action->targetMask = 0;
        action->cmdIndex = CMD_ATTACK;
    }
    // Bug: not set again for each target, so one that is missed after a hit takes the damage of the unit before it
    damage = -1;
    unitSlot = action->unitSlot;
    g_BattleCurrentUnit = unitSlot;
    cmd = action->cmdIndex;
    targets = action->targetMask;
    unitMask = g_UnitBits[(s16)unitSlot];
    g_BattleActionMultiTarget = action->multiTarget;
    g_BattleActionListIndex = action->menuIndex;
    unit = &g_BattleState.units[(s16)unitSlot];
    attackIndex = action->attackIndex;
    g_BattleAttackInfo.targetCount = BattleOpcodeCountActiveBits(targets);
    unit->animId = ANIM_IDLE;
    unit->status &= ~(UNIT_DEFENDING | UNIT_ACTION_QUEUED);
    if ((s16)unitSlot < START_ENEMY) {
        switch (cmd) {
        case CMD_ATTACK:
            g_BattleImpactEffectId = g_KernelData.characters[g_BattleState.units[(s16)unitSlot].actorId].impactEffectID;
            break;
        case CMD_MAGIC:
            id = attackIndex;
            attackEffectId = KERNEL_FIELD(attacks, id, attackEffectID);
            if (attackEffectId == -1) {
                cmd = CMD_ATTACK;
                attackEffectId = 0;
            }
            break;
        case CMD_SUMMON:
            attackEffectId = attackIndex;
            id = attackIndex + SUMMON_START;
            break;
        case CMD_ITEM:
            attackEffectId = attackIndex;
            id = attackIndex;
            break;
        case CMD_DEFEND:
        case CMD_CHANGE:
            targets = unitMask;
            break;
        case CMD_LIMIT:
            id = attackIndex + LIMIT_START;
            g_BattleState.units[(s16)unitSlot].limitBar = 0;
            attackEffectId = attackIndex;
            break;
        }
    } else {
        enemyId =
            g_BattleData.activeEncounter
                .enemyModelIDs[g_BattleData.activeEncounter.formation[(s16)unitSlot - START_ENEMY].enemyTypeIndex];
    }

    // An item can bring back a unit that is not present
    if (cmd != CMD_ITEM) {
        targets &= g_BattleData.unitPresentMask;
    }
    unitMask &= g_BattleData.unitPresentMask;
    if (targets == 0) {
        switch (cmd) {
        case CMD_ATTACK:
            targets = BattleSelectDefaultTargets(TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW);
            break;
        case CMD_MAGIC:
        case CMD_SUMMON:
        case CMD_LIMIT:
            targets = BattleSelectDefaultTargets(KERNEL_FIELD(attacks, id, targetFlags));
            break;
        case CMD_ITEM:
            targets = BattleSelectDefaultTargets(KERNEL_FIELD(items, id, targetFlags));
            break;
        }
    }
    if (unit->status & UNIT_STOPPED) {
        unitMask = 0;
    }
    if (targets != 0 && unitMask != 0) {
        numTargets = BattleOpcodeCountActiveBits(targets);
        if ((s16)unitSlot >= START_ENEMY && cmd == CMD_ATTACK) {
            total = 0;
            for (i = 0; i < NUM_ENEMY_ATTACKS; i++) {
                if (KERNEL_FIELD(enemies, enemyId, attackIDs[i]) != 0xFFFF) {
                    total += g_EnemyAttackWeights[i];
                }
            }
            if (total != 0) {
                total = SysGetRandomByteFromTable() % total;
                for (i = 0; i < NUM_ENEMY_ATTACKS; i++) {
                    if (total < g_EnemyAttackWeights[i]) {
                        break;
                    }
                    total -= g_EnemyAttackWeights[i];
                }
                cmd = CMD_ENEMY_ATTACK;
                id = KERNEL_FIELD(enemies, enemyId, attackIDs[i]);
                animId = KERNEL_FIELD(enemies, enemyId, attackAnims[i]);
                attackEffectId = KERNEL_FIELD(attacks, id, attackEffectID);
            }
        }

        switch (cmd) {
        case CMD_MAGIC:
        case CMD_SUMMON:
        case CMD_LIMIT:
        case CMD_ENEMY_ATTACK:
            power = KERNEL_FIELD(attacks, id, power);
            formula = KERNEL_FIELD(attacks, id, damageFormula);
            g_BattleImpactEffectId = KERNEL_FIELD(attacks, id, impactEffectID);
            g_BattleImpactSfxId = KERNEL_FIELD(attacks, id, impactSfxID);
            if (!(KERNEL_FIELD(attacks, id, flags) & ATTACK_NO_HEAL)) {
                g_BattleHitFlags |= HIT_HEAL;
            }
            if (!(KERNEL_FIELD(attacks, id, flags) & ATTACK_NOT_MP)) {
                g_BattleHitFlags |= HIT_MP;
            }
            break;
        }

        switch (cmd) {
        case CMD_MAGIC:
            animId = ANIM_CAST;
        case CMD_ENEMY_ATTACK:
            cameraId = KERNEL_FIELD(attacks, id,
                                    cameraIDs[numTargets >= 2 ? BATTLE_ATK_CAMERA_MULTI : BATTLE_ATK_CAMERA_SINGLE]);
            BattlePayAttackCost((s16)unitSlot, id, cmd);
            g_BattleAttackInfo.targetFlags = KERNEL_FIELD(attacks, id, targetFlags);
            break;
        case CMD_SUMMON:
            animId = ANIM_CAST;
            cameraId = g_KernelData.attacks[id].cameraIDs[BATTLE_ATK_CAMERA_SINGLE];
            BattlePayAttackCost((s16)unitSlot, id, cmd);
            break;
        case CMD_LIMIT:
            cameraId = g_KernelData.attacks[id].cameraIDs[BATTLE_ATK_CAMERA_SINGLE];
            unit->events |= UNIT_EVENT_USED_LIMIT;
            animId = attackEffectId % NUM_CHARACTER_LIMITS + ANIM_LIMITS;
            break;
        case CMD_ITEM:
            if (targets & g_BattleData.unitPresentMask) {
                cameraId = KERNEL_FIELD(items, id, cameraID);
            } else {
                cameraId = -1;
            }
            power = KERNEL_FIELD(items, id, power);
            formula = KERNEL_FIELD(items, id, damageFormula);
            if ((s16)unitSlot < START_ENEMY) {
                if (targets & PARTY_TEAM_MASK) {
                    animId = ANIM_USE_ITEM;
                } else {
                    animId = ANIM_THROW_ITEM;
                }
            } else {
                animId = ANIM_IDLE;
            }
            if (!(KERNEL_FIELD(items, id, flags) & ATTACK_NO_HEAL)) {
                g_BattleHitFlags |= HIT_HEAL;
            }
            if (!(KERNEL_FIELD(items, id, flags) & ATTACK_NOT_MP)) {
                g_BattleHitFlags |= HIT_MP;
            }
            BattleRemoveReservedItem(id);
            break;
        }

        // Bug: g_BattleHitFlags isn't cleared for each target either, every hit after a critical one is critical
        switch (cmd) {
        case CMD_ATTACK:
            BattleActionQueueAdd((s16)unitSlot, QUEUE_ENTRY_ACTION, animId, cmd, attackEffectId, cameraId);
            for (i = 0; i < NUM_UNIT_SLOTS; i++) {
                if (targets & g_UnitBits[i]) {
                    if (BattleRollPhysicalHit((s16)unitSlot, i)) {
                        g_BattleImpactSfxId = KERNEL_AT(s16, characters, g_BattleState.units[(s16)unitSlot].actorId,
                                                        (g_BattleHitFlags & HIT_CRITICAL)
                                                            ? OFFSET_OF(CharacterBattleData, attackSound[1])
                                                            : OFFSET_OF(CharacterBattleData, attackSound[0]));
                        damage = BattleCalcDamage((s16)unitSlot, i, power, formula);
                    } else {
                        g_BattleImpactSfxId =
                            KERNEL_FIELD(characters, g_BattleState.units[(s16)unitSlot].actorId, attackSound[2]);
                    }
                    BattleApplyHit(i, damage);
                }
            }
            break;
        case CMD_MAGIC:
        case CMD_SUMMON:
        case CMD_ITEM:
        case CMD_LIMIT:
        case CMD_ENEMY_ATTACK:
            BattleActionQueueAdd((s16)unitSlot, QUEUE_ENTRY_ACTION, animId, cmd, attackEffectId, cameraId);
            for (i = 0; i < NUM_UNIT_SLOTS; i++) {
                if (targets & g_UnitBits[i]) {
                    g_BattleAttackInfo.affinity = BattleGetAffinityMask(i, id);
                    if (BattleRollMagicalHit((s16)unitSlot, i, id)) {
                        damage = BattleCalcDamage((s16)unitSlot, i, power, formula);
                    }
                    if (!(g_BattleData.unitPresentMask & g_UnitBits[i])) {
                        damage = -1;
                    }
                    BattleApplyHit(i, damage);
                }
            }
            break;
        case CMD_DEFEND:
            unit->status |= UNIT_DEFENDING;
            break;
        case CMD_CHANGE:
            unit->status ^= UNIT_BACK_ROW;
            animId = ANIM_MOVE_FORWARD;
            if (unit->status & UNIT_BACK_ROW) {
                animId = ANIM_MOVE_BACK;
            }
            BattleActionQueueAdd((s16)unitSlot, QUEUE_ENTRY_ACTION, animId, 0, 0, cameraId);
            break;
        }
    }
    unit->events |= UNIT_EVENT_ACTED;
    BattleApplyHit(-1, 0);
}

// Runs the next action of a queue, returns whether there was one
static s32 BattleExecuteQueuedAction(s32 queue) {
    s32 found = 0;
    BattlePendingActions* pending;
    BattlePendingAction* action;
    s16* readIdx;
    s16* queueReadIdx;
    s32 offset;
    s32 after;
    s32 next;
    u16 idx;

    offset = queue * sizeof(s16);
    idx = g_BattleState.pending.readIdx[queue];
    if (g_BattleState.pending.readIdx[queue] != g_BattleState.pending.writeIdx) {
        pending = &g_BattleState.pending;
        readIdx = g_BattleState.pending.readIdx;
        // &pending->actions[(s16)idx] and &readIdx[queue] with the additions in the order of the original. Without the
        // NULL the compiler moves the second address out of the loop.
        do {
            after = idx + 1;
            action = (BattlePendingAction*)((s16)idx * sizeof(BattlePendingAction) + (s32)pending);
            next = after & (NUM_PENDING_ACTIONS - 1);
            idx = next;
            queueReadIdx = (s16*)(offset + (s32)readIdx);
            *queueReadIdx = idx;
            if (action->queue == queue) {
                BattleExecuteAction(action);
                found = 1;
                break;
            }
            queueReadIdx = NULL;
        } while (next != pending->writeIdx);
    }
    return found;
}

// Shows the pending message or, once the last one is gone, runs an action
static void BattleUpdateActionQueue(void) {
    s32 i;

    BattleActionQueueReset();
    g_BattleCurrentUnit = -1;
    g_BattleFlags &= ~1;
    if (g_BattleMessageId != -1) {
        BattleActionQueueAdd(g_BattleMessageId, QUEUE_ENTRY_MESSAGE, -1, -1, -1, -1);
        g_BattleMessageId = -1;
        g_BattleMessageTimer = 30;
    } else if (g_BattleMessageTimer != 0) {
        g_BattleMessageTimer--;
    } else {
        for (i = 0; i < NUM_PENDING_QUEUES; i++) {
            if (BattleExecuteQueuedAction(i) != 0) {
                break;
            }
        }
    }
    BattleActionQueueAdd(-1, QUEUE_ENTRY_END, -1, -1, -1, -1);
}

void BattleUnusedNop2(void) {}

void BattleUnusedNop3(void) {}
