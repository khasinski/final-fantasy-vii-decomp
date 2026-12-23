//! PSYQ=3.3 CC1=2.7.2

#include "battle/battle.h"
#include "battle/battle_private.h"
#include "unzip.h"

// g_BattleState.setupFlags
#define STATE_SETUP_SAVED_ENEMY_HP 0x4 // the enemies keep their HP from one battle to the next
#define STATE_SETUP_LIMITS 0x8         // the party goes first and has its Limit Breaks only

// g_BattleData.flags
#define EVENT_FORCE_PREEMPTIVE 0x4
#define EVENT_CANNOT_ESCAPE 0x8

// AccessoryRecord.specialEffect
enum {
    ACCESSORY_HASTE = 0,
    ACCESSORY_BERSERK = 1,
    ACCESSORY_CURSE = 2,
    ACCESSORY_REFLECT = 3,
    ACCESSORY_BARRIER = 6,
};

#define SCENE_PACK_BUFFER 0x801C0000
#define SCENE_PACK_SECTORS 4
#define CD_SECTOR_SIZE 2048

#define NUM_LIMITS 12 // per character, 3 in each of the 4 levels

// g_BattleStartFXFlags bits above the four statuses
#define START_FX_HEAL 0x10

#define ERROR_BAD_INVENTORY 0x27
#define SCENE_PARTY_FORWARD 0x3D6 // a pincer attack in which nobody of the party turns round

static void BattleInitLoadSceneData(s32 sceneID, void (*cb)(void));
static void BattleInitEnemyAI(void);
static void BattleInitPartyFromSavemap(void);
static void BattleInitCharStats(ActiveCharacterData* character, BattlePartyWork* partyWork, BattleUnit* battleUnit);
static void BattleInitFormation(void);
static void BattleInitItemList(void);
static void BattleInitPartyScripts(void);
static void BattleInitSetSpeed(s32 speed);
static void BattleInitResetExtraCmds(s32 unitSlot);
static void BattleInitATBTimers(void);
static s32 BattleGetScenePackId(s32 sceneID);
static s32 BattleBoostVal25Percent(s32 value);
static void BattleInitPlayer(void);
static void BattleInitApplyAccStatus(s32 unitSlot, s32 accessory);
static void BattleInitCharCmdMenu(s32 unitSlot);
void BattleInitCharCmdState(s32 unitSlot);
u16 BattleGetRndU16(void);
void BattleQueueMessage(s32 cameraId);
static s32 BattleInitApplyStartFX(s32 unitSlot);
static void BattleInitLimits(s32 charId, s32 learnedLimits, BattleLimitData* data);
static s32 BattleGetEquipEnemySkillMask(SavePartyMember* member);
void BattleInitEnemyUnits(void);

void BattleInitMain(s32 sceneID) {
    s32 mask;
    s32 i;
    s32 tableIndex;
    BattleUnit* unit;
#ifdef BATTLE_INTERNATIONAL
    u8* offsets;
#endif

    SysInitRndTablePos(VSync(-1));
    VSync(-1);

    for (i = 0; i < NUM_PARTY; i++) {
        SysInitPlayerStatFromEquip(i);
        SysInitPlayerStatFromMateria(i);
    }
    SysCalcTotalLureGilPreempVal();
#ifdef BATTLE_INTERNATIONAL
    offsets = SysGetKernBattleTextById(BATTLE_TEXT_OFFSET_ENTRY);
    g_FFTextNumberOffset = offsets[0];
    g_FFTextLetterOffset = offsets[1];
#endif
    BattleActionQueueReset();
    BattleCmdScriptInitTbl();
    BattleHitFormulaInit();
    for (i = 0; i < LEN(g_BattleWork.actionQueue); i++) {
        g_BattleWork.actionQueue[i].priority = 0xFF;
    }
    for (i = 0; i < LEN(g_BattleWork.subActionSlots); i++) {
        g_BattleWork.subActionSlots[i].priority = 0xFF;
    }
    for (i = 0; i < LEN(g_BattleWork.postExecAction); i++) {
        g_BattleWork.postExecAction[i].unitSlot = -1;
    }
    BattleEventQueueInit();
    g_BattleStartMessage = -1;
    BattleBannerSetMessage(-1);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleState.combatant[i].actorId = -1;
        g_BattleState.combatant[i].modelScale = 0x10;
    }
    BattleResetReservedItems();
    BattleInitPlayer();
    BattleInitItemList();
    BattleInitLoadSceneData(sceneID, 0);
    BattleInitEnemyUnits();
    BattleInitSetSpeed(Savemap.battle_speed);

    g_BattleWork.atbWaitMode = (Savemap.config & 0xC0) >> 6;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        BattleUnitCalcSpeed(i);
        unit = &g_BattleState.combatant[i];
        if (unit->actorId != -1) {
            g_BattleState.presentMask |= 1 << i;
        }
    }

    g_BattleState.sceneID = sceneID;
    g_BattleState.encounterType = g_BattleData.activeEncounter.setup.type;
    BattleInitFormation();
    BattleUpdateUnitMasks();
    BattleInitPartyScripts();
    BattleInitEnemyAI();
    BattleExecFormationAIScripts();
    BattleUpdateUnitMasks();
    BattleInitATBTimers();
    BattleInitTurnWorkHPMP();
    g_BattleTimeStopped |= 1;
    for (i = 0; i < NUM_PARTY; i++) {
        BattleAddAutoBattleActionByChance(i, 1);
    }
    if (g_BattleState.setupFlags & STATE_SETUP_LIMITS) {
        BattleInitSetSpeed(0x80);
        g_BattleWork.atbWaitMode = 0;
        for (i = 0; i < NUM_PARTY; i++) {
            BattleInitResetExtraCmds(i);
        }
    } else {
        BattleCheckAllLucky7s();
    }

    if (g_BattleState.setupFlags & STATE_SETUP_SAVED_ENEMY_HP) {
        if (!(g_BattleLoadFlags & STATE_SETUP_SAVED_ENEMY_HP)) {
            g_BattleLoadFlags |= STATE_SETUP_SAVED_ENEMY_HP;
            g_BatresShared.savedEnemyHP.restoreSkipMask = -1;
        }

        tableIndex = g_BattleState.setupParam;
        g_BatresShared.savedEnemyHP.tableIndex = tableIndex;
        mask = 1 << (tableIndex * NUM_ENEMY);

        for (i = 0; i < NUM_ENEMY; i++) {
            if (g_BatresShared.savedEnemyHP.restoreSkipMask & mask) {
                g_BatresShared.savedEnemyHP.restoreSkipMask &= ~mask;
            } else if (g_BattleState.combatant[i + START_ENEMY].actorId != -1) {
                g_BattleState.combatant[i + START_ENEMY].curHP = g_BatresShared.savedEnemyHP.enemyHP[tableIndex][i];
                if (g_BattleState.combatant[i + START_ENEMY].curHP == 0) {
                    g_BattleState.combatant[i + START_ENEMY].status |= STATUS_DEATH;
                    g_BattleState.combatant[i + START_ENEMY].prevStatus |= STATUS_DEATH;
                    g_BattleState.combatant[i + START_ENEMY].stateFlags &= ~(UNIT_TARGETABLE | UNIT_AI_CONTROLLED);
                }
            }
            mask <<= 1;
        }

        BattleUpdateUnitMasks();
    }
}

void BattleInitSetup(s32 sceneID) {
    BattleUnit* unit;
    s32 i;
    s32 firstCleared;

    firstCleared = START_ENEMY;
    if (g_BattleData.isMultiBattle) {
        firstCleared = 0;
        BattleQueueEvent(0, 0, 15, 0);
        BattleQueueEvent(0, 0, 14, 0);
    }
    for (i = 0; i < LEN(g_BattleWork.actionQueue); i++) {
        if (g_BattleWork.actionQueue[i].unitSlot >= firstCleared) {
            g_BattleWork.actionQueue[i].unitSlot = -1;
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleWork.party[i].manipulatedSlot = 0;
    }
    if (g_BattleData.isMultiBattle) {
        BattleInitPartyFromSavemap();
    }
    BattleInitLoadSceneData(sceneID, BattleRunFrame);
    BattleInitEnemyUnits();
    g_BattleState.presentMask = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        BattleUnitCalcSpeed(i);
        unit = &g_BattleState.combatant[i];
        if (unit->actorId != -1) {
            g_BattleState.presentMask |= 1 << i;
        }
    }
    g_BattleState.sceneID = sceneID;
    g_BattleState.encounterType = g_BattleData.activeEncounter.setup.type;
    BattleInitFormation();
    BattleUpdateUnitMasks();
    BattleInitEnemyAI();
    BattleUpdateUnitMasks();
    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleWork.turn[i].atbGauge = ((u8)SysGetRandomByteRange(0x40) + 0x80) << 8;
        BattleInitUnitAction(i);
    }
}

// Rolls the initial ATB gauge of every present unit. The battle type then
// biases it: back attacks and pincers empty the party's, every other type but
// the default fills it. STATE_SETUP_LIMITS overrides both.
static void BattleInitATBTimers(void) {
    s32 timer[NUM_BATTLE_ACTOR];
    s32 presentMask;
    s32 max;
    s32 val;
    s32 t;
    s32 i;

    presentMask = g_BattleData.unitPresentMask;
    max = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleWork.turn[i].atbGauge = 0;
        val = 0;
        if ((presentMask >> i) & 1) {
            val = BattleGetRndU16() >> 1;
            if (max < val) {
                max = val;
            }
        }
        timer[i] = val;
    }
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((presentMask >> i) & 1) {
            switch (g_BattleWork.encounterType) {
            case SETUP_DEFAULT:
            case SETUP_PINCER_2:
                t = timer[i] + 0xE000;
                timer[i] = t - max;
                break;
            case SETUP_BACK_ATTACK:
            case SETUP_PINCER:
                if (i < START_ENEMY) {
                    timer[i] = 0;
                } else {
                    t = timer[i] + 0xF000;
                    timer[i] = t - max;
                }
                break;
            default:
                if (i < START_ENEMY) {
                    timer[i] = 0xFFFE;
                } else {
                    timer[i] = timer[i] >> 3;
                }
                break;
            }
            if (g_BattleState.setupFlags & STATE_SETUP_LIMITS) {
                if (i < NUM_PARTY) {
                    timer[i] = 0xFFFE;
                } else {
                    timer[i] = 0;
                }
            }
            g_BattleWork.turn[i].atbGauge = timer[i];
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_ActiveCharacters[i].atbTimer = g_BattleWork.turn[i].atbGauge;
    }
}

static void BattleInitSetSpeed(s32 speed) { g_BattleWork.battleSpeed = 0x10000 / ((speed * 480 / 256 + 0x78) * 2); }

static void BattleInitPlayer(void) {
    s32 i;
    s32 dexTotal;
    s32 memberCount;
    ActiveCharacterData* character;
    BattlePartyWork* party;
    BattleUnit* unit;
    BattleUnitAttackSetup* setup;
    BattleTurnWork* turn;
    s32 soundIdx;
    s32 bit;
    s32 j;
    u32 enemySkillMateria;
    SavePartyMember* member;
    s32 charId;
    s32 limitCharge;
    u32 limitLevel;
    u16 soundId;
    WeaponRecord* weapon;
    ArmorRecord* armor;

    dexTotal = 0;
    memberCount = 0;
    g_BattleState.playerUnitMask = 0;
    for (i = 0; i < NUM_PARTY; i++) {
        charId = Savemap.partyID[i];
        g_BattleData.actors[i].charId = -1;
        turn = &g_BattleWork.turn[i];
        party = &g_BattleWork.party[i];
        setup = &g_BattleWork.setup[i];
        character = &g_ActiveCharacters[i];
        unit = &g_BattleState.combatant[i];
        if (charId == 0xFF) {
            continue;
        }
        for (j = 0; j < NUM_CHARACTERS; j++) {
            member = &Savemap.party[j];
            if (g_BattleData.flags & EVENT_BATTLE_SQUARE) {
                g_BattleSquareSavedMember = *member;
            }
            if (member->char_id != charId) {
                continue;
            }
            turn->miscFlags = BATTLE_MISC_UNSTEALABLE;
            turn->successorSlot = -1;
            bit = 1;
            turn->formationIndex = 0xFF;
            g_BattleData.actors[i].charId = charId;
            unit->actorId = charId;
            unit->formationIndex = charId + 0x10;
            unit->level = member->level;
            unit->idleActionOverride = 0;
            unit->evadeActionId = 8;
            unit->hurtActionId = 5;
            unit->stateFlags = UNIT_TARGETABLE;
            party->partyMember = member;
            g_BattleState.playerUnitMask |= bit << i;
            if (!(member->order & 1)) {
                unit->stateFlags |= UNIT_BACK_ROW;
            }
            unit->curHP = character->hp;
            unit->curMP = character->mp;
            party->curHP = unit->curHP;
            party->curMP = unit->curMP;
            BattleInitCharStats(character, party, unit);
            unit->backDamageMult = 0x10;
            unit->status = member->status_flags & (STATUS_SADNESS | STATUS_FURY);
            unit->prevStatus = 0;
            turn->statusProtectionMask = character->immuneStatuses;
            setup->targetFlags = character->weapon.targetFlags;
            setup->attackEffectId = character->weapon.attackEffectId;
            setup->damageFormulaId = character->weapon.damageFormula;
            setup->hitChance = character->weapon.attackPercent;
            setup->impactEffectId = character->weapon.impactEffect;
            setup->criticalHitChance = character->weapon.criticalPercent;
            setup->attackElement = character->weapon.attackElement | character->physicalAttackElements;
            setup->cameraMovementId = character->weapon.cameraMovementId;
            setup->specialAttackFlags = character->weapon.specialAttackFlags;
            setup->attackStatusMask = character->physicalAttackStatuses;
            armor = &g_ArmorTable[member->armor];
            unit->physEvade = armor->defensePercent;
            unit->magEvade = armor->magicDefensePercent;
            weapon = &character->weapon;
            BattleInitApplyAccStatus(i, member->accessory);
            unit->stolenGil = 0;
            unit->stolenItem = 0xFFFF;
            for (soundIdx = 0; soundIdx < LEN(weapon->attackSound); soundIdx++) {
                soundId = weapon->attackSound[soundIdx];
                if (weapon->soundIdMask & bit) {
                    soundId |= 0x100;
                }
                setup->attackSound[soundIdx] = soundId;
                bit <<= 1;
            }
            turn->miscFlags &= ~BATTLE_MISC_LONG_RANGE;
            if (character->characterFlags & CHARFLAG_LONG_RANGE) {
                setup->targetFlags &= ~TARGET_SHORT_RANGE;
            }
            if (!(setup->targetFlags & TARGET_SHORT_RANGE)) {
                turn->miscFlags |= BATTLE_MISC_LONG_RANGE;
            }
            turn->atbGauge = 0;
            character->reserved = 0;
            character->atbTimer = 0;
            character->barrierGauge = 0;
            character->mBarrierGauge = 0;
            character->limitGauge = 0;
            character->limitLevel = 1;
            party->limitLevel = LIMIT_LEVEL_DISABLED;
            if (charId < NUM_CHARACTERS) {
                limitLevel = member->limit_level - 1;
                if (limitLevel < 4) {
                    limitCharge = member->limit_charge;
                    party->limitLevel = limitLevel;
                    party->limitBar = limitCharge;
                    party->limitBarUI = limitCharge;
                    party->limitBreakHPDivisor = g_CharacterTable[charId].hpDivisor[limitLevel];
                    character->limitGauge = party->limitBar << 8;
                    character->limitLevel = member->limit_level;
                    BattleInitLimits(charId, member->limit_learn, &character->limits);
                    if (party->limitBreakHPDivisor == 0) {
                        SysSetEngineErrorCode(0x26);
                    }
                } else {
                    SysSetEngineErrorCode(0x26);
                }
            }
            unit->stateFlags |= UNIT_TARGETABLE;
            if (unit->curHP == 0) {
                unit->status |= STATUS_DEATH;
            }
            BattleInitCharCmdMenu(i);
            BattleInitCharCmdState(i);
            if (party->limitBar == 0xFF) {
                BattleEnableLimitToPlayerWithSpeed(i);
                g_BattleWork.turn[i].limitSpeedFlag &= 0xFFFE;
            }
            if (unit->status != 0) {
                BattleInitUnitAction(i);
            }
            enemySkillMateria = BattleGetEquipEnemySkillMask(member);
            party->enemySkillMateriaData = enemySkillMateria;
            party->enemySkillMateriaData2 = enemySkillMateria;
            memberCount += 1;
            dexTotal += member->dexterity;
            break;
        }
    }
    if (memberCount != 0) {
        g_BattleWork.avgPartyDexterity = (dexTotal + (memberCount - 1)) / memberCount + 0x32;
    }
}

// Seeds the three live party slots from the save data: finds each slot's
// party member record, copies HP/MP and the derived battle stats across, then
// applies the equipped accessory, the command list and the row/limit setup.
void BattleInitPartyFromSavemap(void) {
    BattlePartyWork* party;
    ActiveCharacterData* characterRecord;
    BattleUnit* battleUnit;
    BattleTurnWork* turn;
    BattleUnitAttackSetup* setup;
    SavePartyMember* savedPartyMember;
    s32 id;
    s32 i;
    s32 j;

    for (i = 0; i < NUM_PARTY; i++) {
        turn = &g_BattleWork.turn[i];
        party = &g_BattleWork.party[i];
        characterRecord = &g_ActiveCharacters[i];
        battleUnit = &g_BattleState.combatant[i];
        setup = &g_BattleWork.setup[i];
        id = Savemap.partyID[i];
        if (id != 0xFF) {
            for (j = 0; j < NUM_CHARACTERS; j++) {
                savedPartyMember = &Savemap.party[j];
                if (savedPartyMember->char_id == id) {
                    battleUnit->level = savedPartyMember->level;
                    battleUnit->curHP = savedPartyMember->curHP;
                    battleUnit->curMP = savedPartyMember->curMP;
                    turn->prevHP = battleUnit->curHP;
                    turn->prevMP = battleUnit->curMP;
                    BattleInitCharStats(characterRecord, party, battleUnit);
                    turn->statusProtectionMask = characterRecord->immuneStatuses;
                    setup->attackElement =
                        characterRecord->weapon.attackElement | characterRecord->physicalAttackElements;
                    setup->attackStatusMask = characterRecord->physicalAttackStatuses;
                    setup->hitChance = characterRecord->weapon.attackPercent;
                    setup->targetFlags = characterRecord->weapon.targetFlags;
                    turn->miscFlags &= ~BATTLE_MISC_LONG_RANGE;
                    if (characterRecord->characterFlags & CHARFLAG_LONG_RANGE) {
                        setup->targetFlags &= ~TARGET_SHORT_RANGE;
                    }
                    if (!(setup->targetFlags & TARGET_SHORT_RANGE)) {
                        turn->miscFlags |= BATTLE_MISC_LONG_RANGE;
                    }
                    BattleInitApplyAccStatus(i, savedPartyMember->accessory);
                    BattleInitCharCmdMenu(i);
                    BattleInitCharCmdState(i);
                    if (BattleInitApplyStartFX(i) == 0) {
                        BattleInitUnitAction(i);
                    }
                    break;
                }
            }
        }
    }
}

static void BattleInitPartyScripts(void) {
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        if ((g_BattleData.actors[i].charId != -1) && !(g_BattleState.combatant[i].status & STATUS_DEATH)) {
            BattleRunUnitScript(i, 0, 0);
        }
    }
}

// Fixes up party member unitSlot's battle command list: each of the 16 command
// slots gets its target flags from the command table (falling back to the
// weapon's), with extra flags for commands paired with All, and commandColumns ends up
// as the number of command columns in use. The second pass takes Quadra Magic
// away from the spells that cannot switch between one and all targets.
static void BattleInitCharCmdMenu(s32 unitSlot) {
    ActiveCharacterData* e;
    s32 cmd;
    s32 flags;
    s32 id;
    s32 i;

    e = &g_ActiveCharacters[unitSlot];
    e->commandColumns = 1;
    for (i = 0; i < LEN(e->commandMenu); i++) {
        flags = 0xFF;
        cmd = e->commandMenu[i].id;
        if (cmd != 0xFF) {
            flags = g_BattleCommandTable[cmd].targetFlags;
            if (flags == 0xFF) {
                flags = g_BattleWork.setup[unitSlot].targetFlags;
            }
            if (cmd <= CMD_4X_CUT) {
                if (cmd >= CMD_SLASH_ALL) {
                    e->commandMenu[i].allCount = 0xFF;
                }
            }
            if (e->commandMenu[i].initialCursorAction == 7) {
                if (g_BattleWork.turn[unitSlot].miscFlags & BATTLE_MISC_LONG_RANGE) {
                    e->commandMenu[i].initialCursorAction = 0;
                }
                if (e->commandMenu[i].allCount != 0) {
                    if (e->commandMenu[i].id != CMD_2X_CUT) {
                        flags |= TARGET_MULTIPLE_DEFAULT | TARGET_TOGGLE_MULTIPLE;
                    }
                }
                cmd = e->commandMenu[i].id;
                if (cmd == CMD_STEAL || cmd == CMD_MUG) {
                    flags |= TARGET_ONE_ROW_ONLY;
                    if (e->commandMenu[i].allCount != 0) {
                        e->commandMenu[i].initialCursorAction = 0;
                    }
                }
            }
            e->commandColumns = i / 4 + 1;
        }
        e->commandMenu[i].targetFlags = flags;
    }
    for (i = 0; i < NUM_MAGICS_ALL; i++) {
        id = e->enabledMagic[i].id;
        if (id != 0xFF) {
            if (i >= ENEMY_SKILL_START) {
                id += ENEMY_SKILL_START;
            } else if (i >= SUMMON_START) {
                id += SUMMON_START;
            }
            if (i < MAGIC_END) {
                if (!(g_AttackTable[id].targetFlags & TARGET_TOGGLE_MULTIPLE)) {
                    e->enabledMagic[i].quadraAttacksLeft = 0;
                }
            }
        }
    }
}

static void BattleInitResetExtraCmds(s32 unitSlot) {
    s32 i;
    ActiveCharacterData* data;

    data = &g_ActiveCharacters[unitSlot];
    data->commandColumns = 1;
    for (i = 1; i < 4; i++) {
        data->commandMenu[i].id = 0xFF;
        data->commandMenu[i].initialCursorAction = 0;
        data->commandMenu[i].targetFlags = 0;
        data->commandMenu[i].menuOptionFlags = MENU_OPTION_EMPTY | MENU_OPTION_DISABLED;
        data->commandMenu[i].allCount = 0;
        data->commandMenu[i].materiaEffectFlags = 0;
    }
}

// Filters character charId's three limit slots against learnedLimits
// (SavePartyMember.limit_learn), counting the ones actually learned.
static void BattleInitLimits(s32 charId, s32 learnedLimits, BattleLimitData* data) {
    s32 activeLimits;
    s32 i;
    s32 j;

    activeLimits = 0;
    for (i = 0; i < LEN(data->limitId); i++) {
        if (data->limitId[i] != 0xFF) {
            for (j = 0; j < NUM_LIMITS; j++) {
                if (SysGetLimitCmdId(charId, j) == data->limitId[i]) {
                    break;
                }
            }
            if (j == NUM_LIMITS) {
                SysSetEngineErrorCode(0x26);
            } else if ((learnedLimits >> j) & 1) {
                activeLimits++;
                data->targetFlags[i] = data->limitData[i].targetFlags;
            }
        }
    }
    data->reserved = 0;
    data->activeLimits = activeLimits;
}

static s32 BattleGetEnemySkillMask(Materia materia) {
    s32 ret;

    ret = 0;
    if (materia.materiaId != 0xFF && (g_MateriaData[materia.materiaId].materiaType & 0xF) == MATERIA_TYPE_ENEMY_SKILL) {
        ret = materia.ap | 0x80000000;
    }
    return ret;
}

static s32 BattleGetEquipEnemySkillMask(SavePartyMember* member) {
    s32 ret;
    s32 i;

    ret = 0;
    for (i = 0; i < LEN(member->materia_weapon); i++) {
        ret |= BattleGetEnemySkillMask(*(Materia*)&member->materia_weapon[i]);
        ret |= BattleGetEnemySkillMask(*(Materia*)&member->materia_armor[i]);
    }
    return ret;
}

// Applies party member `unitSlot`'s equipped accessory: the status the previously
// equipped one granted is cleared first, then the new accessory's permanent
// status is ORed into the combatant, its turn state and the party record.
static void BattleInitApplyAccStatus(s32 unitSlot, s32 accessory) {
    BattleTurnWork* turn;
    BattlePartyWork* party;
    BattleUnit* battleUnit;
    u8 effect;

    turn = &g_BattleWork.turn[unitSlot];
    party = &g_BattleWork.party[unitSlot];
    battleUnit = &g_BattleState.combatant[unitSlot];
    battleUnit->status &= ~party->accessoryStatusMask;
    turn->statusProtectionMask &= ~party->accessoryStatusMask;
    party->accessoryStatusMask = 0;
    turn->accessoryEffectId = 0xFF;
    if (accessory != 0xFF) {
        effect = g_AccessoryTable[accessory].specialEffect;
        turn->accessoryEffectId = effect;
        switch (effect) {
        case ACCESSORY_HASTE:
            battleUnit->status |= STATUS_HASTE;
            turn->statusProtectionMask |= STATUS_HASTE;
            party->accessoryStatusMask |= STATUS_HASTE;
            break;
        case ACCESSORY_BERSERK:
            battleUnit->status |= STATUS_BERSERK;
            turn->statusProtectionMask |= STATUS_BERSERK;
            party->accessoryStatusMask |= STATUS_BERSERK;
            break;
        case ACCESSORY_CURSE:
            battleUnit->status |= STATUS_D_SENTENCE;
            turn->statusProtectionMask |= STATUS_D_SENTENCE;
            party->accessoryStatusMask |= STATUS_D_SENTENCE;
            turn->statusTimers[TIMER_D_SENTENCE] = 0xFF;
            break;
        case ACCESSORY_REFLECT:
            battleUnit->status |= STATUS_REFLECT;
            turn->statusProtectionMask |= STATUS_REFLECT;
            party->accessoryStatusMask |= STATUS_REFLECT;
            break;
        case ACCESSORY_BARRIER:
            battleUnit->status |= STATUS_BARRIER | STATUS_M_BARRIER;
            party->accessoryStatusMask |= STATUS_BARRIER | STATUS_M_BARRIER;
            break;
        }
    }
}

// by bit of g_BattleStartFXFlags
static const s32 battle_start_statuses[4] = {0, STATUS_SMALL, STATUS_POISON, STATUS_FROG};
static const s32 battle_start_effects[4] = {0, 10, 39, 10}; // event 0x17 parameter

// Applies the pending battle-start effects in g_BattleStartFXFlags to party member
// `unitSlot`: START_FX_HEAL restores half its max HP, bits 0-3 inflict the matching status
// from battle_start_statuses unless the member's turn state already carries it. Returns
// nonzero if any status was inflicted.
static s32 BattleInitApplyStartFX(s32 unitSlot) {
    s32 mask;
    s32 ret;
    s32 i;

    mask = g_BattleWork.turn[unitSlot].statusProtectionMask;
    g_BattleState.combatant[unitSlot].status &= ~STATUS_D_SENTENCE;
    ret = 0;
    if (g_BattleWork.turn[unitSlot].miscFlags & BATTLE_MISC_TRANSFORMED) {
        mask |= STATUS_FROG;
    }
    if (g_BattleStartFXFlags & START_FX_HEAL) {
        g_BattleState.combatant[unitSlot].curHP += g_BattleState.combatant[unitSlot].maxHP >> 1;
        if (g_BattleState.combatant[unitSlot].curHP > g_BattleState.combatant[unitSlot].maxHP) {
            g_BattleState.combatant[unitSlot].curHP = g_BattleState.combatant[unitSlot].maxHP;
        }
        BattleQueueEvent(2, unitSlot, 0x17, 0);
    }
    for (i = 0; i < LEN(battle_start_statuses); i++) {
        if ((g_BattleStartFXFlags >> i) & 1) {
            g_BattleState.combatant[unitSlot].status |= battle_start_statuses[i] & ~mask;
            BattleQueueEvent(2, unitSlot, 0x17, battle_start_effects[i]);
            ret = 1;
        }
    }
    return ret;
}

static void BattleInitCharStats(ActiveCharacterData* character, BattlePartyWork* partyWork, BattleUnit* battleUnit) {
    battleUnit->dexterity = character->dexterity;
    battleUnit->luck = character->luck;
    battleUnit->maxHP = character->baseHp;
    battleUnit->maxMP = character->baseMp;
    battleUnit->physAttack = character->physAttack;
    battleUnit->magAttack = character->magAttack;
    battleUnit->physDefence = character->physDefence;
    battleUnit->magDefence = character->magDefence;
    if (battleUnit->physAttack == 0) {
        battleUnit->physAttack = 1;
    }
    partyWork->maxHP = battleUnit->maxHP;
    partyWork->maxMP = battleUnit->maxMP;
    if (character->characterFlags & CHARFLAG_HP_MP_SWAP) {
        partyWork->capHP = 999;
        partyWork->capMP = 9999;
    } else {
        partyWork->capHP = 9999;
        partyWork->capMP = 999;
    }
}

static const u8 battle_intro_cameras[8] = {0xFF, 50, 51, 52, 53, 0xFF, 13}; // by battle type, 0xFF = none

// Lays out the two sides for the opening of the battle. battle_intro_cameras
// picks the intro for the battle type, then the type decides which zones the
// party and the enemies occupy (zone[0]/zone[1]/zone[2]) and which combatants
// start with UNIT_FACING_REVERSED -- back attacks, side attacks and pincers each
// split the party differently. Finally the front/back row bit is re-derived
// for the three party slots.
static void BattleInitFormation(void) {
    u16 zone[NUM_ZONES];
    s32 enemyMask;
    s32 partyMask;
    s32 sideMask;
    u16 mask;
    s32 back;
    s32 intro;
    s32 i;

    enemyMask = g_BattleState.enemyUnitMask;
    partyMask = g_BattleState.playerUnitMask;
    sideMask = 5;
    if (g_BattleData.activeEncounter.setup.type == SETUP_SIDE_ATTACK_3) {
        sideMask = ~5;
    }
    intro = battle_intro_cameras[g_BattleWork.encounterType];
#ifdef BATTLE_INTERNATIONAL
    if (intro != 0xFF && g_BattleState.sceneID != SCENE_PARTY_FORWARD) {
#else
    if (intro != 0xFF) {
#endif
        BattleQueueMessage(intro);
    }
    mask = 0;
    zone[0] = 0;
    zone[1] = 0;
    zone[2] = 0;
    switch (g_BattleWork.encounterType) {
    case SETUP_DEFAULT:
        mask = enemyMask;
        // fallthrough
    case SETUP_PREEMPTIVE:
        zone[0] = partyMask;
        zone[1] = enemyMask;
        break;
    case SETUP_BACK_ATTACK:
        mask = partyMask;
        zone[0] = enemyMask;
        zone[1] = mask;
        break;
    case SETUP_PINCER:
        zone[1] = partyMask;
        for (i = 0; i < NUM_ENEMY; i++) {
            if ((enemyMask >> (i + START_ENEMY)) & 1) {
                // UNIT_ALT_ZONE's value (0 or 2) is the zone index
                zone[g_BattleState.combatant[i + START_ENEMY].stateFlags & UNIT_ALT_ZONE] |= 1 << (i + START_ENEMY);
            }
        }
        mask = zone[2] | (partyMask & 2);
#ifdef BATTLE_INTERNATIONAL
        if (g_BattleState.sceneID == SCENE_PARTY_FORWARD) {
            mask &= ~partyMask;
        }
#endif
        break;
    default:
        zone[0] = partyMask & sideMask;
        zone[1] = enemyMask;
        zone[2] = partyMask & ~sideMask;
        mask = zone[2];
        for (i = 0; i < NUM_ENEMY; i++) {
            if (((enemyMask >> (i + START_ENEMY)) & 1) && g_BattleData.activeEncounter.formation[i].z >= 0) {
                mask |= 1 << (i + START_ENEMY);
            }
        }
        break;
    }
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleState.combatant[i].stateFlags &= ~(UNIT_ALT_ZONE | UNIT_FACING_REVERSED);
        if ((zone[2] >> i) & 1) {
            g_BattleState.combatant[i].stateFlags |= UNIT_ALT_ZONE;
        }
        if ((mask >> i) & 1) {
            g_BattleState.combatant[i].stateFlags |= UNIT_FACING_REVERSED;
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        back = (g_BattleState.combatant[i].stateFlags & UNIT_BACK_ROW) != 0;
        switch (g_BattleWork.encounterType) {
        case SETUP_DEFAULT:
        case SETUP_PREEMPTIVE:
            break;
        case SETUP_BACK_ATTACK:
            back = !back;
            g_BattleState.combatant[i].stateFlags ^= UNIT_BACK_ROW;
            break;
        default:
            back = 0;
            g_BattleState.combatant[i].stateFlags &= ~UNIT_BACK_ROW;
            break;
        }
        g_BattleData.actors[i].backRow = back;
    }
    g_BattleData.unitZoneMask[0] = zone[0];
    g_BattleData.unitZoneMask[1] = zone[1];
    g_BattleData.unitZoneMask[2] = zone[2];
}

// Builds the in-battle item list from the inventory: every
// inventory slot becomes one BattleItemEntry, with the target and restriction
// flags pulled from the item / weapon / armor / accessory table the id falls
// in. g_BattleItemMenuRowCount ends up as half the number of slots up to the last used one
// (at least 3) -- the row count the item widget scrolls over.
static void BattleInitItemList(void) {
    BattleItemEntry* entry;
    s32 i;
    s32 last;
    s32 rows;
    s32 id;
    s32 count;
    s32 targetFlags;
    s32 flags;

    last = 0;
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        entry = &g_BattleItemList[i];
        id = Savemap.inventory[i];
        count = 0;
        targetFlags = 0;
        flags = BATTLE_ITEM_RESTRICT_MASK;
        if (id != 0xFFFF) {
            count = (u32)id >> 9;
            id &= 0x1FF;
#ifdef RETAIL_JP
            // Only the first Japanese release drops broken inventory slots.
            if (id >= INV_TYPE_ACCESSORY_END || count >= 100 || count == 0) {
                SysSetEngineErrorCode(ERROR_BAD_INVENTORY);
                Savemap.inventory[i] = 0xFFFF;
                continue;
            }
#endif
            if (id < INV_TYPE_ITEM_END) {
                flags = g_ItemTable[id].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = g_ItemTable[id].targetFlags;
            } else if (id < INV_TYPE_WEAPON_END) {
                flags = g_WeaponTable[id - INV_TYPE_WEAPON_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = g_WeaponTable[id - INV_TYPE_WEAPON_START].targetFlags;
            } else if (id < INV_TYPE_ARMOR_END) {
                flags = g_ArmorTable[id - INV_TYPE_ARMOR_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW;
            } else if (id < INV_TYPE_ACCESSORY_END) {
                flags = g_AccessoryTable[id - INV_TYPE_ACCESSORY_START].restrictionMask & BATTLE_ITEM_RESTRICT_MASK;
                targetFlags = TARGET_ENABLE_SELECTION | TARGET_START_ENEMY_ROW;
            }
            last = i + 1;
        }
        entry->id = id;
        entry->count = count;
        entry->targetFlags = targetFlags;
        entry->restrictionMask = flags;
    }
    rows = (last + 1) / 2;
    if (rows < 3) {
        rows = 3;
    }
    g_BattleItemMenuRowCount = rows;
}

void BattleInitEnemyUnits(void) {
    BattleTurnWork* turnWork;
    BattleUnit* combatant;
    SceneEnemy* enemy;
    s32 i;
    s32 j;
    s32 k;
    s32 manipSlotEnd;
    s16 id;
    u16 attack;
    u8 targetFlags;

    g_BattleState.enemyUnitMask = 0;
    for (i = 0; i < LEN(g_BattleWork.enemyTypeCount); i++) {
        g_BattleWork.enemyTypeCount[i] = 0;
    }

    for (i = 0; i < NUM_ENEMY; i++) {
        for (j = 0; j < LEN(g_BattleState.scriptUnitVars[0]); j++) {
            g_BattleState.scriptUnitVars[i + START_ENEMY][j] = 0;
        }
    }

    for (i = 0; i < NUM_ENEMY; i++) {
        turnWork = &g_BattleWork.turn[i + START_ENEMY];
        combatant = &g_BattleState.combatant[i + START_ENEMY];

        // Formation entries still hold SCENE.BIN enemy IDs here; swapped for the type index below
        id = g_BattleData.activeEncounter.formation[i].enemyTypeIndex;
        combatant->actorId = -1;
        combatant->enemyId = -1;
        combatant->stateFlags = 0;
        combatant->status = 0;
        combatant->rootBoneIndex = 0xFF;
        g_BattleWork.subActionSlots[i + START_ENEMY].priority = 0xFF;

        for (j = 0; j < NUM_STATUS_TIMERS; ++j) {
            turnWork->statusTimers[j] = 0;
        }

        for (j = 0; j < NUM_STAT_MULTS; ++j) {
            turnWork->statMults[j] = 0;
        }

        if (id != -1) {
            combatant->enemyId = id;

            for (j = 0; j < LEN(g_BattleWork.enemyTypeCount); j++) {
                if (g_BattleData.activeEncounter.enemyModelIDs[j] == id) {
                    break;
                }
            }

            g_BattleWork.enemyTypeCount[j]++;

            // Swap the SCENE.BIN enemy ID for its type index; all later readers expect the index
            id = j;
            g_BattleData.activeEncounter.formation[i].enemyTypeIndex = id;
            enemy = &g_BattleWork.enemy[id];
            combatant->actorId = id;
            combatant->curHP = combatant->maxHP = enemy->hp;
            combatant->curMP = combatant->maxMP = enemy->mp;
            combatant->physAttack = enemy->strength;
            combatant->magAttack = enemy->magic;
            combatant->physDefence = enemy->defense * 2;
            combatant->magDefence = enemy->magicDef * 2;
            combatant->physEvade = enemy->evade;
            combatant->dexterity = enemy->speed;
            combatant->luck = enemy->luck;
            combatant->level = enemy->level;
            combatant->backDamageMult = enemy->backAttackMultiplier;
            combatant->gil = enemy->gil;
            combatant->exp = enemy->exp;
            combatant->hurtActionId = 1;
            combatant->hurtActionId2 = 1;
            combatant->evadeActionId = 2;
            combatant->idleActionId = 0;
            combatant->status = 0;
            combatant->prevStatus = 0;
            combatant->stolenGil = 0;
            combatant->stolenItem = 0xFFFF;
            // the formation data supplies only UNIT_VISIBLE..UNIT_AI_CONTROLLED
            combatant->stateFlags = g_BattleData.activeEncounter.formation[i].flags & 0x1F;
            combatant->formationRow = g_BattleData.activeEncounter.formation[i].row;

            turnWork->enemy = enemy;
            turnWork->accessoryEffectId = -1;
            turnWork->successorSlot = -1;
            turnWork->formationIndex = -1;
            turnWork->statusProtectionMask = ~enemy->statusImmunities;

            g_BattleState.enemyUnitMask |= 1 << (i + START_ENEMY);

            combatant->formationIndex = 0;
            for (j = 0; j < i; j++) {
                if (g_BattleState.combatant[j + START_ENEMY].enemyId == combatant->enemyId) {
                    combatant->formationIndex++;
                }
            }

            manipSlotEnd = LEN(enemy->manipAttackIDs);
            for (j = 0; j < manipSlotEnd; j++) {
                BattleManipulateAttack* entry = &g_BattleManipulateAttacks[i][j];
                attack = enemy->manipAttackIDs[j];
                entry->attackIndex = -1;
                entry->initialCursorAction = 0;
                entry->targetFlags = 0;
                entry->menuOptionFlags = 3;
                if (attack != 0xFFFF) {
                    for (k = 0; k < LEN(g_BattleWork.attackIDs); k++) {
                        if (g_BattleWork.attackIDs[k] == attack) {
                            targetFlags = g_BattleWork.attacks[k].targetFlags;
                            if (targetFlags != 0) {
                                targetFlags ^= TARGET_START_ENEMY_ROW;
                            }
                            entry->attackIndex = k;
                            entry->targetFlags = targetFlags;
                            entry->menuOptionFlags = 0;
                            break;
                        }
                    }
                }
            }

            for (j = manipSlotEnd; j < LEN(g_BattleManipulateAttacks[0]); j++) {
                BattleManipulateAttack* entry = &g_BattleManipulateAttacks[i][j];
                entry->attackIndex = -1;
                entry->initialCursorAction = 0;
                entry->targetFlags = 0;
                entry->menuOptionFlags = 3;
            }
            turnWork->miscFlags = 0;
        }
    }

    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleWork.enemyTypeCount[g_BattleData.activeEncounter.formation[i].enemyTypeIndex] >= 2) {
            g_BattleWork.turn[i + START_ENEMY].formationIndex = g_BattleState.combatant[i + START_ENEMY].formationIndex;
        }
    }
}

static void BattleInitEnemyAI(void) {
    s32 i;

    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleData.activeEncounter.formation[i].enemyTypeIndex != -1) {
            BattleRunUnitScript(i + START_ENEMY, 0, 0);
        }
    }
    for (i = 0; i < NUM_ENEMY; i++) {
        g_BattleData.activeEncounter.formation[i].flags = g_BattleState.combatant[START_ENEMY + i].stateFlags;
        g_BattleData.actors[START_ENEMY + i].idleActionId = g_BattleState.combatant[START_ENEMY + i].idleActionId;
        g_BattleState.combatant[START_ENEMY + i].prevStatus = g_BattleState.combatant[START_ENEMY + i].status;
    }
}

const s8 g_BattleTypeMap[9] = {0, 1, 2, 3, 4, 3, 3, 3, 5};

static void BattleInitLoadSceneData(s32 sceneID, void (*cb)(void)) {
    u8 dummy[0x100];
    SceneContainer scene;
    s32 sceneChunkID;
    s32 scenePackID;
    s32 formationIndex;
    s32 i;
    u_long* dst;
    s32* scenePackBuffer;
    s32* src;

    scenePackBuffer = (s32*)SCENE_PACK_BUFFER;
    sceneChunkID = sceneID / 4;
    scenePackID = BattleGetScenePackId(sceneChunkID);                       // sector modified based on the Chunk ID
    SystemLoadFileBySector(                                                 // load file from disk
        SystemGetFileLBA(BATTTLE_SCENE) + scenePackID * SCENE_PACK_SECTORS, // Disk sector where to load the file from
        CD_SECTOR_SIZE * SCENE_PACK_SECTORS,                                // Size in bytes to copy
        (u_long*)scenePackBuffer,                                           // Destination
        NULL);
    formationIndex = sceneChunkID - g_BattleScenePackStarts[scenePackID];
    SystemCdWaitCallback(cb); // wait until all data is read, keep executing the vsync
                              // callback until then
    i = scenePackBuffer[formationIndex];
    src = &scenePackBuffer[i];
    dst = (u_long*)&scene;
    Unzip((u8*)src, (u8*)dst);
    formationIndex = sceneID - sceneChunkID * 4;
    SysMemCopy32(g_BattleData.activeEncounter.enemyModelIDs, scene.enemyModelIDs, sizeof(scene.enemyModelIDs));
    SysMemCopy32(&g_BattleData.activeEncounter.setup, &scene.setup[formationIndex], sizeof(BattleSetup));
    SysMemCopy32(&g_BattleData.activeEncounter.camera, &scene.camera[formationIndex], sizeof(scene.camera[0]));
    SysMemCopy32(&g_BattleData.activeEncounter.formation, &scene.formation[formationIndex], sizeof(scene.formation[0]));
    SysMemCopy32(&g_BattleWork.enemy, &scene.enemy, sizeof(scene.enemy));
    SysMemCopy32(&g_BattleWork.attacks, &scene.attacks, sizeof(scene.attacks));
    SysMemCopy32(&g_BattleWork.attackIDs, scene.attackIDs, sizeof(scene.attackIDs));
    SysMemCopy32(&g_BattleWork.attackNames, &scene.attackNames, sizeof(scene.attackNames));
    SysMemCopy32(&g_BattleWork.formationAI, &scene.formationAI, sizeof(FormationAIScripts));
    SysMemCopy32(&g_BattleWork.aiScriptBuffer, &scene.script, sizeof(scene.script));
    if ((g_BattleData.flags & EVENT_FORCE_PREEMPTIVE) &&
        (g_BattleData.activeEncounter.setup.flags & SETUP_NO_PREEMPTIVE_STRIKE)) {
        if (g_BattleData.activeEncounter.setup.type == SETUP_DEFAULT) {
            g_BattleData.activeEncounter.setup.type = SETUP_PREEMPTIVE;
        }
    }
    g_BattleWork.encounterType = (u8)g_BattleTypeMap[g_BattleData.activeEncounter.setup.type];
    if (g_BattleData.flags & EVENT_BATTLE_SQUARE) {
        g_BattleData.activeEncounter.setup.stageID = 37;
        g_BattleData.activeEncounter.setup.flags |= SETUP_CAN_ESCAPE;
        g_BattleData.activeEncounter.setup.cameraID = (SysGetRandomByteFromTable() & 3) + 0x60;
        g_BattleData.activeEncounter.setup.escapeCounter = 1;
        // enemy strength and magic is 25% higher at battle square
        for (i = 0; i < NUM_ENEMY_TYPES; i++) {
            g_BattleWork.enemy[i].hp *= 2;
            g_BattleWork.enemy[i].strength = BattleBoostVal25Percent(g_BattleWork.enemy[i].strength);
            g_BattleWork.enemy[i].magic = BattleBoostVal25Percent(g_BattleWork.enemy[i].magic);
        }
    } else if (g_BattleData.flags & EVENT_CANNOT_ESCAPE) {
        g_BattleData.activeEncounter.setup.flags &= ~SETUP_CAN_ESCAPE;
    }
    if (!(g_BattleData.activeEncounter.setup.flags & SETUP_CAN_ESCAPE)) {
        g_BattleData.flags |= EVENT_CANNOT_ESCAPE;
    }
    g_BattleWork.escapeCounter1 = g_BattleData.activeEncounter.setup.escapeCounter;
    if (g_BattleWork.encounterType == SETUP_PREEMPTIVE || g_BattleWork.encounterType == SETUP_SIDE_ATTACK) {
        g_BattleWork.escapeCounter1 = 1;
    }
    g_BattleWork.escapeCounter2 = g_BattleWork.escapeCounter1;
}

// The pack of SCENE.BIN a scene is in: g_BattleScenePackStarts holds the first scene of each pack
static s32 BattleGetScenePackId(s32 sceneID) {
    u32 i;

    for (i = 1; i < LEN(g_BattleScenePackStarts); i++) {
        if (sceneID < g_BattleScenePackStarts[i]) {
            break;
        }
    }
    return i - 1;
}

static s32 BattleBoostVal25Percent(s32 value) {
    value = value * 125 / 100;
    if (value >= 256) {
        value = 255;
    }
    return value;
}
