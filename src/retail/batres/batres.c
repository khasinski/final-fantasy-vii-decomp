//! PSYQ=3.6 CC1=2.7.2
// The results of a battle after the first Japanese release, where the enemies have longer names.
#include "../battle/battle_work.h"

#define NUM_CHAR_RECORDS LEN(Savemap.party)

// statuses that outlast the battle on the results screen
#define RESULT_STATUS_MASK (STATUS_DEATH | STATUS_SADNESS | STATUS_FURY | STATUS_FROG | STATUS_SMALL)

// g_BattleState.cycleFlags, how the battle ended
#define CYCLE_DEFEAT 0x2
#define CYCLE_ESCAPE 0x4 // the party ran away
#define CYCLE_FLEE 0x8   // Escape, Smoke Bomb
#define CYCLE_WIPED 0x20 // a side has nobody left

// g_BattleData.flags
#define EVENT_NO_REWARDS 0x80
#define EVENT_NO_VICTORY_POSE 0x100

extern u16 g_BattleVictoryMusicPending;
extern u16 g_BattleGameOverMusicPending;

s32 SysCountActiveBits(u32 mask);
void SysLoadNextModule(void);
void SysMenuInitBattleResult(void);
void BattleGiveApToEquippedMateria(s32 slot, s32 ap);
void CommitBattleResults(s32 hpOverride, s32 mpOverride);
void LearnEnemySkills(SavePartyMember* c, u32 skills);
void GiveSharedExp(s32 mask);
void ResetBattleResults(void);
void GivePartyMemberExp(SavePartyMember* c, s32 exp, s32 slot);
s32 LearnLimitBreaks(SavePartyMember* c, s32 kills, s32 limits);

// Ends the battle: waits for the last effects, then hands exp, ap, gil and
// items to the results screen.
void BattleResultsMain(void) {
    s32 gameState;
    s32 absent;
    s32 hp;
    s32 mp;
    s32 flags;
    s32 wait;
    s32 numItems;
    s32 i;
    s32 j;
    s32 numRevived;
    s32 numAlive;
    s32 busy;
    s32 type;
    s32 table;
    s32 skills;
    u16 drop;
    BattleItemEntry* item;
    RetailSceneEnemy* enemy;
    SavePartyMember* c;
    ActiveCharacterData* active;
    u32 exp;

    flags = g_BattleState.cycleFlags;
    absent = Savemap.phs_visibility_mask;
    wait = 0;
    numItems = 0;
    gameState = 0;
    hp = 0;
    mp = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if (g_BattleState.combatant[i].actorId != -1) {
            BattleRunUnitScript(i, 6, 6);
        }
    }
    if (g_BattleState.setupFlags & 4) {
        table = g_BatresShared.savedEnemyHP.tableIndex;
        for (i = 0; i < NUM_ENEMY; i++) {
            g_BatresShared.savedEnemyHP.enemyHP[table][i] = g_BattleState.combatant[i + START_ENEMY].curHP;
        }
    }
    // members revived by the results get the average of what the others have left
    if (g_BattleWork.reviveMask) {
        numRevived = SysCountActiveBits(g_BattleWork.reviveMask);
        numAlive = 0;
        for (i = 0; i < NUM_PARTY + 1; i++) {
            if (g_BattleState.combatant[i].actorId != -1) {
                numAlive++;
                hp += g_BattleState.combatant[i].curHP;
                mp += g_BattleState.combatant[i].curMP;
            }
        }
        hp /= numRevived;
        mp /= numRevived;
        if (numAlive == 0) {
            g_BattleWork.reviveMask = 0;
        }
    }
    if (g_BattleData.flags & EVENT_BATTLE_SQUARE) {
        flags |= EVENT_BATTLE_SQUARE;
    }
    if (g_BattleData.flags & EVENT_NO_REWARDS) {
        flags |= EVENT_NO_REWARDS;
    }
    if (flags & EVENT_BATTLE_SQUARE) {
        flags &= ~CYCLE_WIPED;
    }
    if (flags & CYCLE_WIPED) {
        flags &= ~CYCLE_ESCAPE;
    }
    if (flags & CYCLE_DEFEAT) {
        flags &= ~CYCLE_FLEE;
        // someone was removed from the field instead of falling
        if (g_BattleWork.escapedUnitMask & ALLY_TEAM_MASK) {
            flags &= ~CYCLE_DEFEAT;
            flags |= CYCLE_FLEE;
        }
    }
    ResetBattleResults();
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        BattleQueueEvent(0, i, 4, 0);
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleData.actors[i].status &= RESULT_STATUS_MASK;
        g_BattleData.actors[i].displayStatus = g_BattleData.actors[i].status;
    }
    if (!(flags & CYCLE_FLEE)) {
        if (flags & CYCLE_DEFEAT) {
            if (!(flags & EVENT_BATTLE_SQUARE)) {
                wait = 30;
                BattleQueueMessage(8);
                g_BattleGameOverMusicPending = 1;
            }
        } else if (flags & CYCLE_ESCAPE) {
            if (!(flags & EVENT_BATTLE_SQUARE)) {
                wait = 8;
                for (i = 0; i < NUM_PARTY; i++) {
                    g_BattleState.combatant[i].idleActionOverride = 14;
                }
            }
        } else if ((g_BattleData.activeEncounter.setup.flags & SETUP_NO_VICTORY_POSE) &&
                   !(g_BattleData.flags & EVENT_NO_VICTORY_POSE)) {
            for (i = 0; i < NUM_PARTY; i++) {
                g_BattleState.combatant[i].idleActionOverride = 12;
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
    if (!(g_BattleState.setupFlags & 8)) {
        BattleActionQueueAdd(0, 0, 0, 0);
    }
    if (flags & CYCLE_DEFEAT) {
        g_BattleParams.mode |= 1;
    } else if (flags & (CYCLE_ESCAPE | CYCLE_FLEE)) {
        g_BattleParams.mode |= 8;
    }
    // no enemy was left to beat
    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleState.combatant[i + START_ENEMY].actorId != -1 &&
            !((g_BattleWork.escapedUnitMask >> (i + START_ENEMY)) & 1)) {
            break;
        }
    }
    if (i == NUM_ENEMY) {
        g_BattleParams.mode |= 8;
    }
    for (i = 0; i < 16; i++) {
        BattleRunFrame();
        BattleReleaseUnitReservedItems(10);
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
    if (!(flags & (0x10 | CYCLE_DEFEAT | CYCLE_ESCAPE | CYCLE_FLEE | EVENT_BATTLE_SQUARE | EVENT_NO_REWARDS)) &&
        !(g_BattleState.setupFlags & 0x20)) {
        gameState = 4;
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
                    drop = BattleGetRndItemIdForSteal(enemy, 0, 0, 0x100);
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
            for (j = 0; j < NUM_CHAR_RECORDS; j++) {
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
                    skills = g_BattleWork.party[i].enemySkillMateriaData ^ g_BattleWork.party[i].enemySkillMateriaData2;
                    if (skills) {
                        LearnEnemySkills(c, skills);
                    }
                }
            }
        }
        GiveSharedExp(absent);
    }
    CommitBattleResults(hp, mp);
    BattleStopAllSounds();
    g_VSyncRenderMode = gameState;
    if (g_VSyncRenderMode == 4) {
        SysMenuInitBattleResult();
    }
}
