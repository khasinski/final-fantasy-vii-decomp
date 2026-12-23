//! PSYQ=3.3 CC1=2.6.3
// The random battles of the world map.
#include "world_battles.h"

#define PARTY_SIZE 3
#define NO_MEMBER 0xFF
#define NORMAL_RATE 16
#define SCENE_MASK 0x3FF
#define MODELS_WITH_BATTLES (1 << MODEL_CLOUD | 1 << MODEL_TIFA | 1 << MODEL_CID | 1 << MODEL_BUGGY)
#define SAVED_RATING Savemap.memory_bank_4[0xFC]
#define LAST_BATTLE (*(u16*)&Savemap.memory_bank_4[0xB4])
extern s32 g_WorldBattleSteps;  // negative for a while after entering
extern s32 g_WorldBattleDanger; // grows until there is a battle
extern s32 g_WorldEncountersOn;

s32 SysGetPartyLevel(s32 member);
void WmGetPos2FromPcEntity(VECTOR* position);
s32 WmGetPcEntityWalkmeshFlag(void);
s32 WmGetPcEntityWalkmeshKind(void);
s32 WmGetPcEntityWalkmeshRegion(void);
void WmSetPcEntityPos(VECTOR* position);
u8* WorldGetAreaName(s16 area);
s32 WorldIsInputOn(void);
void WorldStartBattle(s32 battle);
s32 WorldTrackIsMoving(void);

void WorldResetStepsAfterEntering(void);

void CopyAreaName(s16 area) {
    u8* from;
    u8* bank;
    u8* to;
    u8* end;
    s32 terminator;
    u8 character;

    from = WorldGetAreaName(area);
    terminator = 0xFF;
    bank = Savemap.memory_bank_1;
    to = bank + 0x368;
    end = bank + 0x380;
    do {
        character = *from++;
        *to++ = character;
    } while (character != terminator && (s32)to < (s32)end);
}

void WorldSetChocoboRating(s32 rating) { SAVED_RATING = rating; }

s32 WorldGetChocoboRating(void) { return SAVED_RATING; }

s32 WorldIsChocoboFought(void) { return (g_BattleParams.mode >> 3) & 1; }

s32 WorldGetEncounterRate(void) {
    u32 rate;

    rate = g_EncounterRate;
    if (rate > NORMAL_RATE) {
        rate *= 2;
    }
    return rate;
}

s32 WorldGetPreemptiveRate(void) {
    s32 rate;

    rate = g_PreemptiveRate & 0x7F;
    if (rate > NORMAL_RATE) {
        rate *= 2;
    }
    return rate;
}

s32 WorldHasLessBackAttacks(void) { return g_PreemptiveRate >> 7; }

s32 WorldGetChocoboRate(void) { return g_ChocoboRate; }

s32 WorldCanMeetYuffie(void) { return Savemap.memory_bank_2[0x85] & 1; }

s32 WorldAllowsBackAttacks(void) { return 1; }

s32 WorldAllowsSideAttacks(void) {
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTY_SIZE; i++) {
        count += Savemap.partyID[i] != NO_MEMBER;
    }
    return count >= 2;
}

s32 WorldAllowsPincers(void) { return 1; }

void WorldEncounterInit(void) {
    g_WorldBattleDanger = 0;
    WorldResetStepsAfterEntering();
}

void WorldResetStepsAfterEntering(void) { g_WorldBattleSteps = -140; }

void WorldEncounterDelay(void) { g_WorldBattleSteps = -30; }

void WorldSetEncounters(s32 on) { g_WorldEncountersOn = on; }

s32 WorldSelectBattle(void) {
    WorldBattles* set;
    s32 terrain;
    s32 region;
    s32 density;
    s32 level;
    s32 roll;
    s32 sum;
    s32 i;
    s32 retry;
    s32 scene;
    s32 preemptive;
    s32 chocobo;
    s32 yuffie;

    preemptive = 0;
    chocobo = 0;
    yuffie = 0;
    scene = -1;
    terrain = WmGetPcEntityTerrainId();
    region = WmGetPcEntityWalkmeshRegion();
    if (WorldGetEncounterRate()) {
        if (region < 0) {
            region = 0;
        } else if (region >= 16) {
            region = 15;
        }
        if (terrain == 16) {
            terrain = 0;
        }
        if (terrain == 24) {
            terrain = 8;
        }
        // From here on, the list of the terrain
        if (g_WorldBattleTerrains[region][0] == terrain) {
            terrain = 0;
        } else if (g_WorldBattleTerrains[region][1] == terrain) {
            terrain = 1;
        } else if (g_WorldBattleTerrains[region][2] == terrain) {
            terrain = 2;
        } else if (g_WorldBattleTerrains[region][3] == terrain) {
            terrain = 3;
        } else {
            terrain = 0;
        }
        set = &g_WorldBattles[region][terrain];
        density = set->density >> 8;
        if (density) {
            g_WorldBattleDanger += (WorldGetEncounterRate() << 10) / density;
        } else {
            g_WorldBattleDanger += 0x7FFF;
        }
        if (WmRandom() < g_WorldBattleDanger >> 8 && (set->density & 1)) {
            if (WmRandom() < g_WorldYuffieChances[region] &&
                (WmGetPcEntityTerrainId() == 1 || WmGetPcEntityTerrainId() == 25) && WorldCanMeetYuffie()) {
                level = SysGetPartyLevel(0);
                for (i = 0; i < LEN(g_WorldYuffieBattles); i++) {
                    if (level <= g_WorldYuffieBattles[i].level) {
                        break;
                    }
                }
                if (i >= LEN(g_WorldYuffieBattles)) {
                    i = LEN(g_WorldYuffieBattles) - 1;
                }
                roll = g_WorldYuffieBattles[i].scene;
                roll &= 0x3FF;
                if (WmGetPcEntityTerrainId() == 25) {
                    scene = roll + 1;
                } else {
                    scene = roll;
                }
                yuffie = 1;
            } else {
                g_WorldBattleDanger = 0;
                if (WmGetPcEntityWalkmeshFlag() && WorldGetChocoboRate() && WmIsPcEntityModelInMask(7)) {
                    roll = (WmRandom() << 12) / WorldGetChocoboRate();
                    sum = set->chocobo[0];
                    if (roll < sum) {
                        scene = set->chocobo[0] & SCENE_MASK;
                    } else if (roll < (sum += set->chocobo[1])) {
                        scene = set->chocobo[1] & SCENE_MASK;
                    } else if (roll < (sum += set->chocobo[2])) {
                        scene = set->chocobo[2] & SCENE_MASK;
                    } else if (roll < (sum += set->chocobo[3])) {
                        scene = set->chocobo[3] & SCENE_MASK;
                    }
                    for (i = 0; i < LEN(g_WorldChocoboRatings); i++) {
                        if (g_WorldChocoboRatings[i].scene == scene) {
                            break;
                        }
                    }
                    if (i < LEN(g_WorldChocoboRatings)) {
                        WorldSetChocoboRating(g_WorldChocoboRatings[i].rating);
                    }
                    chocobo = scene != -1;
                }
                preemptive = WmRandom() < WorldGetPreemptiveRate();
                if (!preemptive) {
                    if (WorldAllowsBackAttacks() && scene < 0) {
                        roll = WmRandom() << (WorldHasLessBackAttacks() + 8);
                        sum = set->backAttack[0];
                        if (roll < sum) {
                            scene = set->backAttack[0] & SCENE_MASK;
                        } else if (roll < (sum += set->backAttack[1])) {
                            scene = set->backAttack[1] & SCENE_MASK;
                        }
                    }
                    if (WorldAllowsSideAttacks() && scene < 0 && (roll = WmRandom() << 8) < (sum = set->sideAttack)) {
                        scene = set->sideAttack & SCENE_MASK;
                    }
                    if (WorldAllowsPincers() && scene < 0) {
                        roll = WmRandom() << (WorldHasLessBackAttacks() + 8);
                        sum = set->pincer;
                        if (roll < sum) {
                            scene = set->pincer & SCENE_MASK;
                        }
                    }
                }
                if (scene < 0) {
                    retry = 0;
                    do {
                        roll = WmRandom() << 8;
                        sum = set->normal[0];
                        if (roll < sum) {
                            scene = set->normal[0] & SCENE_MASK;
                        } else if (roll < (sum += set->normal[1])) {
                            scene = set->normal[1] & SCENE_MASK;
                        } else if (roll < (sum += set->normal[2])) {
                            scene = set->normal[2] & SCENE_MASK;
                        } else if (roll < (sum += set->normal[3])) {
                            scene = set->normal[3] & SCENE_MASK;
                        } else if (roll < (sum += set->normal[4])) {
                            scene = set->normal[4] & SCENE_MASK;
                        } else if (roll < (sum += set->normal[5])) {
                            scene = set->normal[5] & SCENE_MASK;
                        }
                    } while (retry++ < 1 && scene == LAST_BATTLE);
                }
            }
        }
    }
    if (scene != -1) {
        LAST_BATTLE = scene;
        WorldSetMusicForced(1);
        PlayMusicTrack(chocobo ? 5 : 4);
    }
    return scene | (preemptive << 31) | (yuffie << 30);
}

void WorldUpdateEncounter(void) {
    VECTOR position;
    VECTOR previous;
    s32 map;
    s32 kind;
    s32 isEarly;
    s32 battle;

    map = WmGetWmId();
    if (g_FieldState.battlesDisabled == 0 && map != WORLD_MAP_UNDERWATER && !WorldTrackIsMoving() && WorldIsInputOn()) {
        kind = WmGetPcEntityWalkmeshKind();
        WmGetPosFromPcEntity(&position);
        WmGetPos2FromPcEntity(&previous);
        if (WmIsPcEntityModelInMask(MODELS_WITH_BATTLES) && g_WorldEncountersOn) {
            if ((kind == 0) && (position.vx != previous.vx || position.vz != previous.vz)) {
                if ((g_WorldBattleSteps == 8) || (g_WorldBattleSteps == 16)) {
                    SysUpdateCatsBell();
                }
                isEarly = g_WorldBattleSteps < 16;
                g_WorldBattleSteps += 1;
                if (isEarly == 0) {
                    g_WorldBattleSteps = 0;
                    battle = WorldSelectBattle();
                    if (battle != -1) {
                        WmSetPcEntityPos(&previous);
                        WorldStartBattle(battle);
                    }
                }
            }
        } else {
            g_WorldBattleSteps = 0;
        }
    }
}
