//! PSYQ=3.3 CC1=2.6.3
// What the world map takes over from the saved game and leaves there, and where the player goes from here.
#include "world_private.h"
#include <savevars.h>

#define CAMERA_ANGLE_MASK 0xFFF
#define FIRST_CHECKED_BYTE 0x380 // of the memory banks: the part of the world map
#define NUM_CHECKED_BYTES 0x80
#define FIELD_AFTER_BATTLE 0x2100 // for WorldSetFieldToLoad

enum { MODEL_HIGHWIND_WITH_CHOCOBO = 43 };
// From PROGRESS_HIGHWIND on the Highwind is on the map, its own music only comes with PROGRESS_HIGHWIND_MUSIC
enum { PROGRESS_HIGHWIND = 1000, PROGRESS_HIGHWIND_MUSIC = 1200, PROGRESS_LATE = 1580, PROGRESS_REFITTED = 1620 };

#define PROGRESS (*(u16*)Savemap.memory_bank_1)
#define MENU_LOCKED (*(u16*)&Savemap.memory_bank_1[BANK1_MENU_LOCKED_LO])
#define COUNTDOWN_ON Savemap.memory_bank_1[BANK1_COUNTDOWN]
#define ULTIMATE_WEAPON_DEFEATED (Savemap.memory_bank_1[BANK1_MIXED_FLAGS] & 1)

// Memory bank 4 ends with the state of the world map
#define CRATER_CHANGED (Savemap.memory_bank_4[0x86] & 0x10)
#define SAVED_ACTORS ((WorldSavedActor*)&Savemap.memory_bank_4[0xB8])
#define SAVED_FLAGS ((s32*)&Savemap.memory_bank_4[0xE8])
#define SAVED_BRIDGES (*(s32*)&Savemap.memory_bank_4[0xF4])
#define SAVED_CAMERA (*(u16*)&Savemap.memory_bank_4[0xF8]) // angle, view, mode of the small map
#define SAVED_BRIDGE_BLOCKED (*(u16*)&Savemap.memory_bank_4[0xB6])
#define SAVED_NEXT_FLAG Savemap.memory_bank_4[0xFB]
#define SAVED_MODEL Savemap.memory_bank_4[0xFD]
#define SAVED_MAP Savemap.memory_bank_4[0xFE]
#define SAVED_CHECKSUM Savemap.memory_bank_4[0xFF]

#define MAP_PARTY (&Savemap.memory_bank_2[BANK2_FIELD_PARTY])
#define IS_IN_PARTY(member) (MAP_PARTY[0] == (member) || MAP_PARTY[1] == (member) || MAP_PARTY[2] == (member))

typedef struct {
    u16 x;
    u16 z;
} WorldFlag; // planted on the snow map to find the way

extern s32 g_WorldExit;
extern s32 g_WorldExitField;
extern s32 g_WorldExitBattle;
extern s32 g_WorldCountdownOn;

void SystemCdromAbortLoading(void);
void WorldInitAllEntityStructs(WorldSavedActor* saved);
void WorldBuildPartyChangeLists(u32 before, u32 after);
s32 WorldScriptIsDataInStoreStack(void);
void WorldScriptSetFirstToStoreStack(u8 model);
void WorldSetPcEntityModelId(s8 model);
void WorldSyncPartyMembers(u8* slots, u8* next, s32 notify);
void WorldRandomInit(s32 seed);
void WorldBridgesRestore(u32 state);
s32 WorldBridgesSave(void);
void WorldBridgeSetBlocked(s32 frames);
void WorldSnowReset(s16 flag);
s16 WorldSnowGetNextFlag(void);
u8 WorldScriptGetTopFromStoreStack(void);
void WorldActorsSave(void);
void WorldCountdownReset(void);

void WorldAbortModelLoading(void) {
    SystemCdromAbortLoading();
    g_WorldCharacterLoading = 0;
}

// After the refit the airship flies without its propellers
void WorldSetHighwindRefitted(s32 on) { g_WorldHighwindRefitted = on; }

s32 WorldIsHighwindRefitted(void) { return g_WorldHighwindRefitted; }

// The number of the file with the textures and scripts of the map, which follows the story
#ifdef RETAIL_JP
s32 WorldGetDataFile(void) {
    s32 file;

    if (PROGRESS >= PROGRESS_HIGHWIND) {
        file = ULTIMATE_WEAPON_DEFEATED;
        if (PROGRESS >= PROGRESS_REFITTED) {
            file |= 2;
        }
        if (PROGRESS >= PROGRESS_LATE) {
            return (file | 4) + 1;
        }
        return file + 1;
    }
    return 0;
}
#else
s32 WorldGetDataFile(void) {
    s32 isDefeated;
    s32 isRefitted;

    if (PROGRESS >= PROGRESS_HIGHWIND) {
        if (PROGRESS < PROGRESS_LATE) {
            isDefeated = ULTIMATE_WEAPON_DEFEATED;
            if (PROGRESS >= PROGRESS_REFITTED) {
                return (isDefeated | 2) + 1;
            }
            return isDefeated + 1;
        }
        isRefitted = PROGRESS >= PROGRESS_REFITTED;
        if (CRATER_CHANGED) {
            return (isRefitted | 2) + 5;
        }
        return isRefitted + 5;
    }
    return 0;
}
#endif

s32 WorldIsBeforeHighwindMusic(void) {
    u16 progress = PROGRESS;
    return progress >= PROGRESS_HIGHWIND && progress < PROGRESS_HIGHWIND_MUSIC;
}

s32 WorldGetSavedMap(void) { return SAVED_MAP; }

void WorldReadSavemap(s32* exit, s32* field, s32 isNotSnow) {
    VECTOR position;
    WorldFlag* flag;
    s32* slot;
    u32 view;
    s32 i;
    s32 sum;

    sum = 0;
    for (i = FIRST_CHECKED_BYTE; i < FIRST_CHECKED_BYTE + NUM_CHECKED_BYTES; i++) {
        sum += Savemap.memory_bank_1[i];
    }
    if (sum & 0xFF) {
        WorldDebugError(2);
    }
    if (exit != NULL) {
        g_WorldExit = *exit;
    } else {
        g_WorldExit = WORLD_EXIT_FIELD;
    }
    if (field != NULL) {
        g_WorldExitField = *field;
    } else {
        g_WorldExitField = 0;
    }
    view = (SAVED_CAMERA >> 12) & 3;
    WorldSetCamView(view < VIEW_AIRSHIP ? view : VIEW_HIGH);
    if ((g_WorldExit == WORLD_EXIT_FIELD && g_WorldExitField == 0) || (u32)(g_WorldExit - WORLD_EXIT_BATTLE) < 2) {
        WorldSetCamRot(SAVED_CAMERA & CAMERA_ANGLE_MASK);
    }
    WorldUiMapSetMode(SAVED_CAMERA >> 14);
    WorldSyncPartyMembers(MAP_PARTY, Savemap.partyID, 0);
#ifdef RETAIL_JP
    WorldRandomInit(Savemap.game_timer_fraction);
#else
    WorldRandomInit(Savemap.time);
#endif
    WorldBridgesRestore(SAVED_BRIDGES);
    WorldBridgeSetBlocked(SAVED_BRIDGE_BLOCKED);
    WorldInitAllEntityStructs(SAVED_ACTORS);
    if (isNotSnow) {
        MENU_LOCKED &= ~MENU_PHS_AND_SAVE;
    } else {
        WorldSnowReset(SAVED_NEXT_FLAG);
        if (g_WorldExit == WORLD_EXIT_BATTLE) {
            for (i = 0, flag = (WorldFlag*)SAVED_FLAGS; i < NUM_SNOW_FLAGS; i++) {
                if (*(s32*)flag != 0) { // x and z are both 0 when there is no flag
                    WorldInsertInEntityStructList();
                    WorldInitActiveEntityStruct(i + MODEL_FLAG);
                    position.vx = flag->x;
                    position.vy = 0;
                    position.vz = flag->z;
                    WorldSetActiveEntityPos(&position);
                }
                flag++;
            }
        } else {
            for (i = NUM_SNOW_FLAGS - 1, slot = SAVED_FLAGS + NUM_SNOW_FLAGS - 1; i >= 0; i--) {
                *slot-- = 0;
            }
        }
    }
#ifndef RETAIL_JP
    WorldCountdownReset();
#endif
}

void WorldWriteSavemap(void) {
    VECTOR position;
    s32* flag;
    s32 i;
    s32 sum;

    if (WorldGetCameraView() == VIEW_HIGH && WorldGetMapId() != WORLD_MAP_SNOW) {
        WorldSetCamRot(0);
    }
    SAVED_CAMERA = (WorldGetRealCamRot() & CAMERA_ANGLE_MASK) | ((WorldGetCameraView() << 12) & 0x3000) |
                   (WorldUiMapGetMode() << 14);
    SAVED_MODEL = WorldGetModelIdFromPcEntity();
    if (SAVED_MODEL == MODEL_HIGHWIND && WorldModelIsChocobo(WorldScriptGetTopFromStoreStack())) {
        SAVED_MODEL = MODEL_HIGHWIND_WITH_CHOCOBO;
    }
    WorldActorsSave();
    SAVED_MAP = WorldGetMapId();
    SAVED_BRIDGES = WorldBridgesSave();
    SAVED_BRIDGE_BLOCKED = WorldBridgeIsBlocked();
    if (SAVED_MAP == WORLD_MAP_SNOW) {
        SAVED_NEXT_FLAG = WorldSnowGetNextFlag();
        for (i = 0, flag = SAVED_FLAGS; i < NUM_SNOW_FLAGS; i++, flag++) {
            if (WorldSetActiveEntityWithModelId(i + MODEL_FLAG)) {
                WorldGetPosFromActiveEntity(&position);
                *flag = (u16)position.vx | (position.vz << 16);
            } else {
                *flag = 0;
            }
        }
    }
    sum = 0;
    for (i = FIRST_CHECKED_BYTE; i < FIRST_CHECKED_BYTE + NUM_CHECKED_BYTES - 1; i++) {
        sum += Savemap.memory_bank_1[i];
    }
    SAVED_CHECKSUM = -sum;
}

// Tells the caller of the module where the player goes, locks the menu entries again and saves the state of the map
void WorldGetExit(s32* exit, s32* field, s32* battle) {
    if (exit != NULL) {
        *exit = g_WorldExit;
    }
    if (field != NULL) {
        *field = g_WorldExitField;
    }
    if (battle != NULL) {
#ifdef RETAIL_JP
        *battle = g_WorldExitBattle;
#else
        s32 flags = g_WorldExitBattle;

        if (g_WorldCountdownOn) {
            flags |= WORLD_BATTLE_TIMER_FLAG;
        }
        *battle = flags;
#endif
    }
    MENU_LOCKED |= MENU_PHS_AND_SAVE;
    WorldWriteSavemap();
}

// Puts the player back into the vehicle in which the map was left
void WorldRestoreVehicle(void) {
    u32 model;

    model = SAVED_MODEL;
    if (model >= MODEL_HIGHWIND) {
        if (model >= MODEL_HIGHWIND_WITH_CHOCOBO) {
            WorldSetActiveEntityWithModelId(MODEL_CHOCOBO);
            WorldPlayerBoard();
            model = MODEL_HIGHWIND;
        }
        WorldSetActiveEntityWithModelId(model);
        WorldPlayerBoard();
        WorldSetPlayerDirection(WorldGetActiveEntityTotalRot());
    }
}

// The high byte is the number of the entrance, from 1, and bit 0 tells which of its two places is taken.
// Bug: a number below 0x100, as for diving, reads behind the table. No field is loaded then, the map starts again
void WorldSetFieldToLoad(s32 field) {
    WorldEntrance* entrance;

    entrance = &g_WorldEntrances[((((field >> 8) - 1) << 1) & 0x1FE) | (field & 1)];
    g_FieldState.eventCmdParam = entrance->field;
    g_FieldState.pcPosX = entrance->x;
    g_FieldState.pcPosY = entrance->y;
    g_FieldState.pcPosI = entrance->triangle;
    g_WorldExit = WORLD_EXIT_FIELD;
    g_WorldExitField = field;
    g_FieldState.pcDirection = entrance->directions[0];
}

void WorldSetBattleToLoad(s32 battle) {
    if (battle & WORLD_BATTLE_YUFFIE) {
        WorldSetFieldToLoad(FIELD_AFTER_BATTLE);
    }
    g_WorldExit = WORLD_EXIT_BATTLE;
    g_WorldExitBattle = battle;
}

#ifndef RETAIL_JP
void WorldStartCountdown(s32 seconds) {
    volatile u32* timer = &Savemap.countdown_timer_seconds; // without the pointer the code differs

    *timer = seconds;
    g_WorldCountdownOn = 1;
    COUNTDOWN_ON = 1;
}

void WorldCountdownReset(void) {
    g_WorldCountdownOn = 0;
    COUNTDOWN_ON = 0;
}
#endif

void WorldExitToTitle(void) {
    g_WorldExit = WORLD_EXIT_TITLE;
    g_WorldExitField = 0;
    g_WorldExitBattle = 0;
}

s32 WorldGetExitKind(void) { return g_WorldExit; }

s32 WorldGetExitField(void) { return g_WorldExitField; }

void WorldSyncPartyMembers(u8* slots, u8* next, s32 notify) {
    s32 before;
    s32 after;
    s32 changed;
    s32 mask;
    u32 i;
    u8 id;

    before = (1 << slots[0]) | (1 << slots[1]) | (1 << slots[2]);
    after = (1 << next[0]) | (1 << next[1]) | (1 << next[2]);
    if (notify) {
        WorldBuildPartyChangeLists(before, after);
    }
    changed = before & ~after;
    for (i = 0; i < NUM_PARTY; i++) {
        mask = 1 << slots[i];
        if (changed & mask) {
            slots[i] = CHAR_EMPTY;
        }
    }
    changed = ~before & after;
    i = 0;
    for (id = 0; changed != 0; changed = (u32)changed >> 1, id++) {
        if (changed & 1) {
            for (; i < NUM_PARTY; i++) {
                if (slots[i] == CHAR_EMPTY) {
                    break;
                }
            }
            if (i >= NUM_PARTY) {
                return;
            }
            slots[i++] = id;
        }
    }
}

s32 WorldGetPcCharModelIdFromParty(void) {
    if (!IS_IN_PARTY(CHAR_CLOUD)) {
        if (!IS_IN_PARTY(CHAR_TIFA)) {
            return IS_IN_PARTY(CHAR_CID) ? MODEL_CID : MODEL_CLOUD;
        }
        return MODEL_TIFA;
    }
    return MODEL_CLOUD;
}

void WorldSyncPartyAndPcModel(void) {
    void (*setModel)();
    s32 model;

    WorldSyncPartyMembers(MAP_PARTY, Savemap.partyID, WorldGetMapId() != WORLD_MAP_UNDERWATER);
    if (WorldGetMapId() != WORLD_MAP_UNDERWATER) {
        model = WorldGetPcCharModelIdFromParty() & 0xFF;
        setModel = WorldScriptIsDataInStoreStack() ? WorldScriptSetFirstToStoreStack : WorldSetPcEntityModelId;
        setModel(model);
    }
}
