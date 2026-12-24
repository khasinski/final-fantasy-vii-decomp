//! PSYQ=3.3 CC1=2.7.2

// Versions: the demo and the first Japanese release define nothing. RETAIL stands for all the later releases, where a
// character without HP does not get any from a level gained in reserve.

#include "battle/battle_private.h"
#include "main/main_private.h"

// A character who gets EXP. The stats are the first six of StatIndex, then ROW_HP and ROW_MP.
typedef struct {
    s32 tier; // level bracket, 0..7, indexes the growth curve
    u8 charId;
    u8 level;
    u8 pad0;
    u8 pad1;
    u16 baseStat[8];
    u16 stat[8];
    u8* curve; // of each stat, and of the EXP
    u32 expStart;
    u32 exp;
    s32 expGain;
    s32 startLevelExp;
    s32 nextLevelExp[16];
    u32 expLevelStart;
    u32 expLevelEnd;
} BatresRow;

#define MAX_LEVEL 99
#define MAX_EXP 999999999
#define LEVEL_BAR_WIDTH 61

// statuses that outlast the battle on the results screen
#define RESULT_STATUS_MASK (STATUS_DEATH | STATUS_SADNESS | STATUS_FURY | STATUS_FROG | STATUS_SMALL)

// g_BattleParams.mode after the battle, for the field scripts and the world map
#define BATTLE_RESULT_LOST 0x1
#define BATTLE_RESULT_NOT_WON 0x8 // ran away, or no enemy was beaten

// BattleUnit.idleActionOverride
#define IDLE_VICTORY 12
#define IDLE_ESCAPED 14

#define MESSAGE_DEFEAT 8 // battle message, shown when the party has lost

// Savemap.memory_bank_4: AP of all battles, four bytes
#define BANK4_TOTAL_AP 2

// The last entries of BatresRow.stat and BatresRow.curve
enum { ROW_HP = STAT_LUCK + 1, ROW_MP, CURVE_EXP };

// The first index of g_StatGrowthRolls
enum { ROLLS_STAT, ROLLS_HP, ROLLS_MP };

// in BATTLE
void BattleQueueMessage(s32 stringId);
void BattleGiveApToEquippedMateria(s32 partyId, s32 ap); // s16 and u16 there, but no conversion is made here

// in the main program
s32 SysCountActiveBits(u32 mask);
void SysLoadNextModule(void);
void SysResetObtainedMateria(void);
void SysMenuInitBattleResult(void);
void SysResultsExpInit(s32 absentMask);
u8 SysGetRandomByteFromTable(void);

static void CommitBattleResults(s32 sharedHp, s32 sharedMp);
static void LearnEnemySkills(SavePartyMember* c, u32 skills);
static void GiveReserveExp(s32 mask);
static void ResetBattleResults(void);
static void GivePartyMemberExp(SavePartyMember* c, s32 exp, s32 slot);
static void LoadResultsRow(BatresRow* p, SavePartyMember* c);
static void StoreResultsRow(BatresRow* p, SavePartyMember* c);
static void InitResultsRow(BatresRow* p);
static void GiveExp(BatresRow* p);
static void GrowStat(BatresRow* p, s32 stat);
static void GrowMaxHp(BatresRow* p);
static void GrowMaxMp(BatresRow* p);
static s32 CalcTotalExp(BatresRow* p, s32 level);
s32 LearnLimitBreaks(SavePartyMember* c, s32 kills, s32 limits);

// Ends the battle: plays its last pose and music, writes the inventory and the state of the party back to the save
// data, and hands EXP, AP, gil and items to the results screen.
void BattleResultsMain(void) {
    s32 renderMode;
    s32 absent;
    s32 hp;
    s32 mp;
    s32 flags;
    s32 wait;
    s32 numItems;
    s32 i;
    s32 j;
    s32 numMerged;
    s32 numPresent;
    s32 busy;
    s32 type;
    s32 table;
    s32 skills;
    u16 drop;
    BattleItemEntry* item;
    SceneEnemy* enemy;
    SavePartyMember* c;
    ActiveCharacterData* active;
    u32 exp;

    flags = g_BattleState.cycleFlags;
    absent = Savemap.phs_visibility_mask;
    wait = 0;
    numItems = 0;
    renderMode = VSYNC_RENDER_NONE;
    hp = 0;
    mp = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (g_BattleState.combatant[i].actorId != -1) {
            BattleRunUnitScript(i, AI_SCRIPT_BATTLE_END, PRIORITY_COMMAND);
        }
    }
    if (g_BattleState.setupFlags & BATTLE_MODE_KEEP_ENEMY_HP) {
        table = g_BatresShared.savedEnemyHP.tableIndex;
        for (i = 0; i < NUM_ENEMY; i++) {
            g_BatresShared.savedEnemyHP.enemyHP[table][i] = g_BattleState.combatant[i + START_ENEMY].curHP;
        }
    }
    // The Transform of Cait Sith has merged the party into one unit. Each of the merged members gets an equal share of
    // the HP and MP that are left.
    if (g_BattleWork.reviveMask) {
        numMerged = SysCountActiveBits(g_BattleWork.reviveMask);
        numPresent = 0;
        for (i = 0; i < START_ENEMY; i++) {
            if (g_BattleState.combatant[i].actorId != -1) {
                numPresent++;
                hp += g_BattleState.combatant[i].curHP;
                mp += g_BattleState.combatant[i].curMP;
            }
        }
        hp /= numMerged;
        mp /= numMerged;
        if (numPresent == 0) {
            g_BattleWork.reviveMask = 0;
        }
    }
    // from here on `flags` has bits of BattleEndFlags and of BattleEventType, which do not collide
    if (g_BattleData.flags & EVENT_BATTLE_SQUARE) {
        flags |= EVENT_BATTLE_SQUARE;
    }
    if (g_BattleData.flags & EVENT_BATTLE_NO_REWARDS) {
        flags |= EVENT_BATTLE_NO_REWARDS;
    }
    if (flags & EVENT_BATTLE_SQUARE) {
        flags &= ~BATTLE_END_SIDE_GONE;
    }
    if (flags & BATTLE_END_SIDE_GONE) {
        flags &= ~BATTLE_END_ESCAPED;
    }
    if (flags & BATTLE_END_DEFEAT) {
        flags &= ~BATTLE_END_ESCAPE_EFFECT;
        // someone was removed from the field instead of falling
        if (g_BattleWork.escapedUnitMask & ALLY_TEAM_MASK) {
            flags &= ~BATTLE_END_DEFEAT;
            flags |= BATTLE_END_ESCAPE_EFFECT;
        }
    }
    ResetBattleResults();
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        BattleQueueEvent(EVENT_QUEUE_VSYNC, i, VSYNC_EVENT_CLOSE_MENU, 0);
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleData.actors[i].status &= RESULT_STATUS_MASK;
        g_BattleData.actors[i].displayStatus = g_BattleData.actors[i].status;
    }
    if (!(flags & BATTLE_END_ESCAPE_EFFECT)) {
        if (flags & BATTLE_END_DEFEAT) {
            if (!(flags & EVENT_BATTLE_SQUARE)) {
                wait = 30;
                BattleQueueMessage(MESSAGE_DEFEAT);
                g_BattleGameOverMusicPending = 1;
            }
        } else if (flags & BATTLE_END_ESCAPED) {
            if (!(flags & EVENT_BATTLE_SQUARE)) {
                wait = 8;
                for (i = 0; i < NUM_PARTY; i++) {
                    g_BattleState.combatant[i].idleActionOverride = IDLE_ESCAPED;
                }
            }
        } else if ((g_BattleData.activeEncounter.setup.flags & SETUP_VICTORY_POSE) &&
                   !(g_BattleData.flags & EVENT_BATTLE_NO_VICTORY_POSE)) {
            for (i = 0; i < NUM_PARTY; i++) {
                g_BattleState.combatant[i].idleActionOverride = IDLE_VICTORY;
            }
            wait = 49;
            g_BattleVictoryMusicPending = 1;
        }
    }
    busy = g_BattleVictoryMusicPending | g_BattleGameOverMusicPending;
    if (!busy) {
        SysLoadNextModule();
    }
    for (i = 0; i < wait; i++) {
        BattleRunFrame();
    }
    while (g_BattleVictoryMusicPending | g_BattleGameOverMusicPending) {
        BattleRunFrame();
    }
    if (busy) {
        SysLoadNextModule();
    }
    if (!(g_BattleState.setupFlags & BATTLE_MODE_LIMIT_ONLY)) {
        BattleActionQueueAdd(0, QUEUE_ENTRY_FADE_OUT, 0, 0);
    }
    if (flags & BATTLE_END_DEFEAT) {
        g_BattleParams.mode |= BATTLE_RESULT_LOST;
    } else if (flags & (BATTLE_END_ESCAPED | BATTLE_END_ESCAPE_EFFECT)) {
        g_BattleParams.mode |= BATTLE_RESULT_NOT_WON;
    }
    // no enemy was left to beat
    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleState.combatant[i + START_ENEMY].actorId != -1 &&
            !((g_BattleWork.escapedUnitMask >> (i + START_ENEMY)) & 1)) {
            break;
        }
    }
    if (i == NUM_ENEMY) {
        g_BattleParams.mode |= BATTLE_RESULT_NOT_WON;
    }
    for (i = 0; i < 16; i++) {
        BattleRunFrame();
        BattleReleaseUnitReservedItems(BATTLE_UNIT_NONE);
        for (j = 0; j < NUM_PARTY; j++) {
            BattleReleaseUnitReservedItems(j);
        }
    }
    BattleBannerSetMessage(-1);
    for (i = 0; i < MAX_INVENTORY_COUNT; i++) {
        item = &g_BattleItemList[i];
        Savemap.inventory[i] = 0xFFFF;
        if (item->id != 0xFFFF) {
            Savemap.inventory[i] = (item->id & 0x1FF) | ((item->count << 9) & ~0x1FF);
        }
    }
    if (!(flags & (BATTLE_END_TIME_OUT | BATTLE_END_DEFEAT | BATTLE_END_ESCAPED | BATTLE_END_ESCAPE_EFFECT |
                   EVENT_BATTLE_SQUARE | EVENT_BATTLE_NO_REWARDS)) &&
        !(g_BattleState.setupFlags & BATTLE_MODE_NO_REWARDS)) {
        renderMode = VSYNC_RENDER_BATTLE_RESULT;
        for (i = 0; i < NUM_ENEMY; i++) {
            type = g_BattleData.activeEncounter.formation[i].enemyTypeIndex;
            if (type == -1) {
                continue;
            }
            enemy = &g_BattleWork.enemy[type];
            if ((g_BattleState.combatant[i + START_ENEMY].status & (STATUS_DEATH | STATUS_PETRIFY)) &&
                !((g_BattleWork.escapedUnitMask >> (i + START_ENEMY)) & 1)) {
                g_BattleRewards.exp += g_BattleState.combatant[i + START_ENEMY].exp;
                g_BattleRewards.gil += g_BattleState.combatant[i + START_ENEMY].gil;
                g_BattleRewards.ap += enemy->ap;
                if (!(g_BattleWork.turn[i + START_ENEMY].miscFlags & (BATTLE_MISC_UNSTEALABLE | BATTLE_MISC_MORPHED))) {
                    drop = BattleGetRndItemIdForSteal(enemy, 0, 0, 0x100); // 0: items to drop
                    if (drop != 0xFFFF) {
                        for (j = 0; j < numItems; j++) {
                            if (g_BattleRewards.items[j].id == drop) {
                                g_BattleRewards.items[j].quantity++;
                                break;
                            }
                        }
                        if (j == numItems) {
                            g_BattleRewards.items[numItems].id = drop;
                            g_BattleRewards.items[numItems].quantity = 1;
                            numItems++;
                        }
                    }
                }
            }
        }
        if (g_GilRate) {
            g_BattleRewards.gil = g_BattleRewards.gil * g_GilRate >> 4;
        }
        SysResetObtainedMateria();
        for (i = 0; i < NUM_PARTY; i++) {
            for (j = 0; j < NUM_CHARACTERS; j++) {
                if (Savemap.partyID[i] == Savemap.party[j].char_id) {
                    exp = 0;
                    absent &= ~(1 << Savemap.partyID[i]);
                    c = &Savemap.party[j];
                    active = &g_ActiveCharacters[i];
                    if (!(g_BattleState.combatant[i].status & (STATUS_DEATH | STATUS_PETRIFY))) {
                        BattleGiveApToEquippedMateria(i, g_BattleRewards.ap);
                        exp = g_BattleRewards.exp;
                        if (active->expRate) {
                            exp = exp * active->expRate >> 4;
                        }
                    }
                    GivePartyMemberExp(c, exp, i);
                    g_BattleRewards.levels[i].newLimitBreaks =
                        LearnLimitBreaks(c, g_BattleWork.party[i].killCount, g_BattleWork.party[i].limitCount);
                    skills = g_BattleWork.party[i].enemySkillMateriaData ^ g_BattleWork.party[i].enemySkillsAtStart;
                    if (skills) {
                        LearnEnemySkills(c, skills);
                    }
                }
            }
        }
        GiveReserveExp(absent);
    }
    CommitBattleResults(hp, mp);
    BattleStopAllSounds();
    g_VSyncRenderMode = renderMode;
    if (g_VSyncRenderMode == VSYNC_RENDER_BATTLE_RESULT) {
        SysMenuInitBattleResult();
    }
}

// Writes the party back to the save data. sharedHp and sharedMp are for the members in reviveMask.
static void CommitBattleResults(s32 sharedHp, s32 sharedMp) {
    SavePartyMember* c;
    SavePartyMember* src;
    SavePartyMember* dst;
    union {
        u8 bytes[4];
        s32 value;
    } totalAp; // not aligned in the save data
    u32 i;
    s32 unitSlot;
    s32 j;
    s32 k;
    s32 hp;
    s32 mp;
    s32 id;
    s32 leader;

    for (i = 0; i < sizeof(totalAp); i++) {
        totalAp.bytes[i] = Savemap.memory_bank_4[BANK4_TOTAL_AP + i];
    }
    totalAp.value += g_BattleRewards.ap;
    for (i = 0; i < sizeof(totalAp); i++) {
        Savemap.memory_bank_4[BANK4_TOTAL_AP + i] = totalAp.bytes[i];
    }
    for (unitSlot = 0; unitSlot < NUM_PARTY; unitSlot++) {
        hp = g_BattleState.combatant[unitSlot].curHP;
        mp = g_BattleState.combatant[unitSlot].curMP;
        id = g_BattlePartyIDs[unitSlot];
        if ((g_BattleWork.reviveMask >> unitSlot) & 1) {
            hp = sharedHp;
            mp = sharedMp;
        }
        if (hp == LUCKY_7777) { // All Lucky 7s do not outlast the battle
            hp = 1;
        }
        for (j = 0; j < NUM_CHARACTERS; j++) {
            c = &Savemap.party[j];
            if (id == c->char_id) {
                c->curHP = hp;
                c->curMP = mp;
                c->limit_charge = g_BattleWork.party[unitSlot].limitBar;
                c->status_flags = g_BattleState.combatant[unitSlot].status & (STATUS_SADNESS | STATUS_FURY);
                if (g_BattleState.setupFlags & BATTLE_MODE_LEARN_LIMITS) {
                    if (c->char_id == CHAR_CLOUD) {
                        for (k = 0; k < NUM_CHARACTER_LIMITS; k++) {
                            if (SysGetLimitCmdId(id, k) != LIMIT_CMD_NONE) {
                                c->limit_learn |= 1 << k;
                            }
                        }
                        c->limit_level = 4;
                        c->limit_charge = 0;
                    }
                }
                break;
            }
        }
    }
    // what happened in the Battle Square does not last
    if (g_BattleData.flags & EVENT_BATTLE_SQUARE) {
        leader = g_BattleSquareSavedMember.char_id;
        for (j = 0; j < NUM_CHARACTERS; j++) {
            if (leader == Savemap.party[j].char_id) {
                dst = &Savemap.party[j];
                src = &g_BattleSquareSavedMember;
                *dst = *src; // a copy without the pointers compiles to other registers
                return;
            }
        }
    }
}

// Adds the skills to every Enemy Skill materia of the character. They stand in place of its AP.
static void LearnEnemySkills(SavePartyMember* c, u32 skills) {
    u32 bits;
    s32 i;
    u8 id;

    bits = skills << 8;
    for (i = 0; i < LEN(c->materia_weapon); i++) {
        id = c->materia_weapon[i];
        if (id != 0xFF && (g_MateriaData[id].materiaType & 0xF) == MATERIA_TYPE_ENEMY_SKILL) {
            c->materia_weapon[i] |= bits;
        }
        id = c->materia_armor[i];
        if (id != 0xFF && (g_MateriaData[id].materiaType & 0xF) == MATERIA_TYPE_ENEMY_SKILL) {
            c->materia_armor[i] |= bits;
        }
    }
}

// Gives half of the EXP to the characters in `mask`, who were not in the party.
static void GiveReserveExp(s32 mask) {
    SavePartyMember* c;
    s32 hp;
    s32 mp;
    s32 i;
    u8 id;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        id = Savemap.party[i].char_id;
        if (id < NUM_CHARACTERS && ((mask >> id) & 1)) {
            c = &Savemap.party[i];
            hp = c->hp_base;
            mp = c->mp_base;
            GivePartyMemberExp(c, g_BattleRewards.exp / 2, -1);
#ifdef RETAIL
            if (c->curHP == 0) {
                continue;
            }
#endif
            if (hp < c->hp_base) {
                c->curHP += c->hp_base - hp;
            }
            if (mp < c->mp_base) {
                c->curMP += c->mp_base - mp;
            }
        }
    }
}

static void ResetBattleResults(void) {
    s32 mask;
    s32 i;

    mask = 0;
    g_BattleRewards.exp = 0;
    g_BattleRewards.ap = 0;
    g_BattleRewards.gil = 0;
    for (i = 0; i < LEN(g_BattleRewards.items); i++) {
        g_BattleRewards.items[i].id = -1;
        g_BattleRewards.items[i].enabled = 0;
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleRewards.levels[i].newLimitBreaks = 0;
        g_BattleRewards.levels[i].level = 0;
    }
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] == CHAR_EMPTY) {
            mask |= 1 << i;
        }
    }
    SysResultsExpInit(mask);
}

// slot: party slot whose EXP the results screen counts up, -1 = none
static void GivePartyMemberExp(SavePartyMember* c, s32 exp, s32 slot) {
    BatresRow row;
    s32 i;

    LoadResultsRow(&row, c);
    if (slot != -1) {
        g_ResultsExp.fraction[slot] = 0;
        g_ResultsExp.startLevel[slot] = row.level;
    }
    InitResultsRow(&row);
    row.expGain = exp;
    GiveExp(&row);
    if (slot != -1) {
        g_ResultsExp.target[slot] = row.exp;
        g_ResultsExp.exp[slot] = row.expStart;
        g_ResultsExp.levelExp[slot][0] = row.startLevelExp;
        for (i = 0; i < LEN(g_ResultsExp.levelExp[0]) - 1; i++) {
            g_ResultsExp.levelExp[slot][i + 1] = row.nextLevelExp[i];
        }
    }
    StoreResultsRow(&row, c);
}

static void LoadResultsRow(BatresRow* p, SavePartyMember* c) {
    p->charId = c->char_id;
    p->level = c->level;
    p->baseStat[STAT_STRENGTH] = c->strength;
    p->baseStat[STAT_VITALITY] = c->vitality;
    p->baseStat[STAT_MAGIC] = c->magic;
    p->baseStat[STAT_SPIRIT] = c->spirit;
    p->baseStat[STAT_DEXTERITY] = c->dexterity;
    p->baseStat[STAT_LUCK] = c->luck;
    p->baseStat[ROW_HP] = c->hp_base;
    p->baseStat[ROW_MP] = c->mp_base;
    p->expStart = c->exp;
}

static void StoreResultsRow(BatresRow* p, SavePartyMember* c) {
    c->level = p->level;
    c->strength = p->stat[STAT_STRENGTH];
    c->vitality = p->stat[STAT_VITALITY];
    c->magic = p->stat[STAT_MAGIC];
    c->spirit = p->stat[STAT_SPIRIT];
    c->dexterity = p->stat[STAT_DEXTERITY];
    c->luck = p->stat[STAT_LUCK];
    c->hp_base = p->stat[ROW_HP];
    c->mp_base = p->stat[ROW_MP];
    c->exp = p->exp;
    c->exp_to_next_level = p->expLevelEnd - p->exp;
    c->level_progress_bar = 0;
    if (p->expLevelEnd != p->expLevelStart) {
        c->level_progress_bar = (p->exp - p->expLevelStart) * LEVEL_BAR_WIDTH / (p->expLevelEnd - p->expLevelStart);
    }
    if (p->level >= MAX_LEVEL) {
        c->exp_to_next_level = 0;
        c->level_progress_bar = LEVEL_BAR_WIDTH;
    }
}

static void InitResultsRow(BatresRow* p) {
    s32 i;

    p->curve = g_CharacterTable[p->charId].curve;
    for (i = 0; i < LEN(p->stat); i++) {
        if (p->baseStat[i] == 0) {
            p->baseStat[i] = 1;
        }
        p->stat[i] = p->baseStat[i];
    }
    for (i = LEN(p->nextLevelExp) - 1; i >= 0; i--) {
        p->nextLevelExp[i] = 0;
    }
}

static void GiveExp(BatresRow* p) {
    s32 i;
    s32 stat;
    s32 lv;
    u32 next;

    p->exp = p->expStart + p->expGain;
    i = 0;
    if (p->exp > MAX_EXP) {
        p->exp = MAX_EXP;
    }
    p->startLevelExp = CalcTotalExp(p, p->level - 1);
    p->expLevelStart = p->startLevelExp;
    lv = p->level;
    while (lv < MAX_LEVEL) {
        next = CalcTotalExp(p, lv);
        p->expLevelEnd = next;
        if (i < LEN(p->nextLevelExp)) {
            p->nextLevelExp[i] = next;
            i++;
        }
        if (p->exp < next) {
            break;
        }
        for (stat = 0; stat < ROW_HP; stat++) {
            GrowStat(p, stat);
        }
        GrowMaxHp(p);
        GrowMaxMp(p);
        p->level++;
        p->expLevelStart = next;
        lv = p->level;
    }
}

// EXP needed to rise from level 1 past `level`. Also picks the level bracket for the growth.
static s32 CalcTotalExp(BatresRow* p, s32 level) {
    s32 total;
    s32 i;

    total = 0;
    p->tier = 0;
    if (level != 0) {
        if (level < 61) {
            p->tier = (level - 1) / 10;
        } else {
            p->tier = (level - 61) / 20 + 6;
        }
    }
    for (i = 1; i <= level; i++) {
        total += g_StatGrowthCurves[p->curve[CURVE_EXP]][p->tier].mul * i * i / 10;
    }
    return total;
}

// Column of g_StatGrowthRolls: how far a stat is behind its curve, plus a random number from 1 to 8.
static s32 RollGrowthRank(s32 difference) {
    s32 v;

    v = difference + (SysGetRandomByteFromTable() & 7) + 1;
    if (v < 0) {
        v = 0;
    } else if (v >= sizeof(g_StatGrowthRolls[0]) / sizeof(g_StatGrowthRolls[0][0])) { // LEN would compare signed
        v = LEN(g_StatGrowthRolls[0]) - 1;
    }
    return v;
}

static s32 CalcStatGrowth(BatresRow* p, s32 level, s32 stat) {
    return g_StatGrowthCurves[p->curve[stat]][p->tier].mul * level / 100 +
           g_StatGrowthCurves[p->curve[stat]][p->tier].add;
}

static s32 CalcHpGrowth(BatresRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[ROW_HP]][p->tier].mul * level +
           g_StatGrowthCurves[p->curve[ROW_HP]][p->tier].add * 40;
}

static s32 CalcMpGrowth(BatresRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[ROW_MP]][p->tier].mul * level / 10 +
           g_StatGrowthCurves[p->curve[ROW_MP]][p->tier].add * 2;
}

static void GrowStat(BatresRow* p, s32 stat) {
    s32 v;

    v = p->stat[stat] +
        g_StatGrowthRolls[ROLLS_STAT][RollGrowthRank(CalcStatGrowth(p, p->level + 1, stat) - p->stat[stat])];
    if (v >= 101) {
        v = 100;
    }
    p->stat[stat] = v;
}

static void GrowMaxHp(BatresRow* p) {
    s32 cur;
    s32 next;
    s32 v;

    cur = CalcHpGrowth(p, p->level);
    next = CalcHpGrowth(p, p->level + 1);
    v = p->stat[ROW_HP] +
        (next - cur) * g_StatGrowthRolls[ROLLS_HP][RollGrowthRank(cur * 100 / p->stat[ROW_HP] - 100)] / 100;
    if (v >= 10000) {
        v = 9999;
    }
    p->stat[ROW_HP] = v;
}

static void GrowMaxMp(BatresRow* p) {
    s32 cur;
    s32 next;
    s32 v;

    cur = CalcMpGrowth(p, p->level);
    next = CalcMpGrowth(p, p->level + 1);
    v = p->stat[ROW_MP] +
        (next - cur) * g_StatGrowthRolls[ROLLS_MP][RollGrowthRank(cur * 100 / p->stat[ROW_MP] - 100)] / 100;
    if (v >= 1000) {
        v = 999;
    }
    p->stat[ROW_MP] = v;
}

// Counts kills and Limit Break uses and sets the Limits they teach, three bits per level. Returns the new ones.
s32 LearnLimitBreaks(SavePartyMember* c, s32 kills, s32 limits) {
    s32 killCount;
    s32 learned;
    s32 charId;
    s32 level;
    u16 before;
    s32 uses;

    level = (c->limit_level - 1) & 3;
    charId = c->char_id;
    learned = c->limit_learn;
    killCount = c->kill_count;
    before = learned;
    killCount += kills;
    if (killCount > 0xFFFF) {
        killCount = 0xFFFF;
    }
    if (charId < NUM_CHARACTERS) {
        s32 bit;
        s32 i;

        // kills open the first limit of the next level
        bit = 1 << 3;
        for (i = 0; i < LEN(g_CharacterTable[charId].killsToLevel); i++) {
            if (!(learned & bit) && g_CharacterTable[charId].killsToLevel[i] != 0xFFFF &&
                killCount >= g_CharacterTable[charId].killsToLevel[i]) {
                learned |= bit;
            }
            bit <<= 3;
        }
    }
    if (level < 3) {
        uses = (&c->limit_lv1_count)[level];
        uses += limits;
        if (uses > 0xFFFF) {
            uses = 0xFFFF;
        }
        if (charId < NUM_CHARACTERS) {
            u16* need;
            s32 bit;
            s32 i;

            // using the Limits of a level teaches its second and third one
            bit = 1 << 1;
            need = g_CharacterTable[charId].limitUses[level];
            for (i = 0; i < level; i++) {
                bit <<= 3;
            }
            for (i = 0; i < LEN(g_CharacterTable[charId].limitUses[level]); i++) {
                if (!(learned & bit) && need[i] != 0xFFFF && uses >= need[i]) {
                    learned |= bit;
                }
                bit <<= 1;
            }
        }
        (&c->limit_lv1_count)[level] = uses;
    }
    c->kill_count = killCount;
    c->limit_learn = learned;
    return (u16)(before ^ learned);
}
