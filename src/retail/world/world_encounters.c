//! PSYQ=3.3 CC1=2.6.3
// The random battles of the world map.
#include "world_battles.h"
#include <battle/battle.h>
#include <savevars.h>
#include <main/sysmenu.h>

#define SCENE_MASK 0x3FF
#define PLACE_NAME (0x300 + BANK4_PLACE_NAME) // from the first memory bank
#define MODELS_WITH_BATTLES (CHARACTER_MASK | 1 << MODEL_BUGGY)
#define SAVED_RATING Savemap.memory_bank_4[0xFC]
#define LAST_BATTLE (*(u16*)&Savemap.memory_bank_4[0xB4])
extern s32 g_WorldBattleSteps;  // frames of movement since the last check, negative for a while after entering
extern s32 g_WorldBattleDanger; // grows until there is a battle
extern s32 g_WorldEncountersOn;

s32 SysGetCloudLevel(s32 unused); // always the level of Cloud, even when somebody else leads
u32 WorldGetPcEntityWalkmeshFlag(void);
void WorldSetPcEntityPos(VECTOR* position);
u8* WorldGetAreaName(s16 area);

void CopyAreaName(s16 area) {
    u8* from;
    u8* bank;
    u8* to;
    u8* end;
    s32 terminator;
    u8 character;

    from = WorldGetAreaName(area);
    terminator = TEXT_END;
    // memory_bank_4 gives other code
    bank = Savemap.memory_bank_1;
    to = bank + PLACE_NAME;
    end = bank + PLACE_NAME + PLACE_NAME_LENGTH;
    do {
        character = *from++;
        *to++ = character;
    } while (character != terminator && (s32)to < (s32)end); // pointers would compare unsigned
}

void WorldSetChocoboRating(s32 rating) { SAVED_RATING = rating; }

s32 WorldGetChocoboRating(void) { return SAVED_RATING; }

s32 WorldIsBattleEscaped(void) { return (g_BattleParams.mode & BATTLE_RESULT_ESCAPED) != 0; }

s32 WorldGetEncounterRate(void) {
    u32 rate;

    rate = g_EncounterRate;
    if (rate > RATE_NORMAL) {
        rate *= 2;
    }
    return rate;
}

s32 WorldGetPreemptiveRate(void) {
    s32 rate;

    rate = PREEMPTIVE_CHANCE(g_PreemptiveRate);
    if (rate > RATE_NORMAL) {
        rate *= 2;
    }
    return rate;
}

// Also fewer pincer attacks
s32 WorldHasLessBackAttacks(void) { return PREEMPTIVE_MASTERED(g_PreemptiveRate); }

s32 WorldGetChocoboRate(void) { return g_ChocoboRate; }

s32 WorldCanMeetYuffie(void) { return Savemap.memory_bank_2[0x85] & 1; }

s32 WorldAllowsBackAttacks(void) { return 1; }

s32 WorldAllowsSideAttacks(void) {
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < NUM_PARTY; i++) {
        count += Savemap.partyID[i] != CHAR_EMPTY;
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

// Returns the scene with the flags of WORLD_BATTLE_ (game.h), or -1. The sums of the chances also hold the numbers of
// the scenes, so each chance is a little higher, by less than 1 of 64. In a full list the last one loses as much
s32 WorldSelectBattle(void) {
    WorldBattles* set;
    s32 terrain;
    s32 region;
    s32 rarity;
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
    terrain = WorldGetPcEntityTerrainId();
    region = WorldGetPcEntityWalkmeshRegion();
    if (WorldGetEncounterRate()) {
        if (region < 0) {
            region = 0;
        } else if (region >= NUM_REGIONS) {
            region = NUM_REGIONS - 1;
        }
        if (terrain == 16) {
            terrain = TERRAIN_GRASS;
        }
        if (terrain == TERRAIN_QUICKSAND) {
            terrain = TERRAIN_DESERT;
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
        rarity = set->rarity >> 8;
        if (rarity) {
            g_WorldBattleDanger += (WorldGetEncounterRate() << 10) / rarity;
        } else { // no battles here, but the first check on a terrain with some may well start one
            g_WorldBattleDanger += 0x7FFF;
        }
        if (WorldRandom() < g_WorldBattleDanger >> 8 && (set->rarity & 1)) {
            if (WorldRandom() < g_WorldYuffieChances[region] &&
                (WorldGetPcEntityTerrainId() == TERRAIN_FOREST || WorldGetPcEntityTerrainId() == TERRAIN_JUNGLE) &&
                WorldCanMeetYuffie()) {
                level = SysGetCloudLevel(0);
                for (i = 0; i < LEN(g_WorldYuffieBattles); i++) {
                    if (level <= g_WorldYuffieBattles[i].level) {
                        break;
                    }
                }
                if (i >= LEN(g_WorldYuffieBattles)) {
                    i = LEN(g_WorldYuffieBattles) - 1;
                }
                roll = g_WorldYuffieBattles[i].scene;
                roll &= SCENE_MASK;
                if (WorldGetPcEntityTerrainId() == TERRAIN_JUNGLE) {
                    scene = roll + 1;
                } else {
                    scene = roll;
                }
                yuffie = 1;
            } else {
                g_WorldBattleDanger = 0;
                if (WorldGetPcEntityWalkmeshFlag() && WorldGetChocoboRate() &&
                    WorldIsPcEntityModelInMask(CHARACTER_MASK)) {
                    roll = (WorldRandom() << 12) / WorldGetChocoboRate();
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
                preemptive = WorldRandom() < WorldGetPreemptiveRate();
                if (!preemptive) {
                    if (WorldAllowsBackAttacks() && scene < 0) {
                        roll = WorldRandom() << (WorldHasLessBackAttacks() + 8);
                        sum = set->backAttack[0];
                        if (roll < sum) {
                            scene = set->backAttack[0] & SCENE_MASK;
                        } else if (roll < (sum += set->backAttack[1])) {
                            scene = set->backAttack[1] & SCENE_MASK;
                        }
                    }
                    if (WorldAllowsSideAttacks() && scene < 0 &&
                        (roll = WorldRandom() << 8) < (sum = set->sideAttack)) {
                        scene = set->sideAttack & SCENE_MASK;
                    }
                    if (WorldAllowsPincers() && scene < 0) {
                        roll = WorldRandom() << (WorldHasLessBackAttacks() + 8);
                        sum = set->pincer;
                        if (roll < sum) {
                            scene = set->pincer & SCENE_MASK;
                        }
                    }
                }
                if (scene < 0) {
                    retry = 0;
                    do {
                        roll = WorldRandom() << 8;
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
        PlayMusicTrack(chocobo ? MUSIC_CHOCOBO_BATTLE : MUSIC_BATTLE);
    }
    return scene | (preemptive * WORLD_BATTLE_PREEMPTIVE) | (yuffie * WORLD_BATTLE_YUFFIE);
}

void WorldUpdateEncounter(void) {
    VECTOR position;
    VECTOR previous;
    s32 map;
    s32 kind;
    s32 isEarly;
    s32 battle;

    map = WorldGetMapId();
    if (g_FieldState.battlesDisabled == 0 && map != WORLD_MAP_UNDERWATER && !WorldTrackIsMoving() && WorldIsInputOn()) {
        kind = WorldGetPcEntityWalkmeshKind();
        WorldGetPosFromPcEntity(&position);
        WorldGetPos2FromPcEntity(&previous);
        if (WorldIsPcEntityModelInMask(MODELS_WITH_BATTLES) && g_WorldEncountersOn) {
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
                        WorldSetPcEntityPos(&previous);
                        WorldStartBattle(battle);
                    }
                }
            }
        } else {
            g_WorldBattleSteps = 0;
        }
    }
}
