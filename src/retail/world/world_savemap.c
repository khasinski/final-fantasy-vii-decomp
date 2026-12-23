//! PSYQ=3.3 CC1=2.6.3
// What the world map takes over from the saved game and leaves there, and where the player goes from here.
#include "world_private.h"

#define NO_BATTLES_MASK 0x300
#define CAMERA_ANGLE_MASK 0xFFF
#define FIRST_CHECKED_BYTE 0x380 // of the memory banks: the part of the world map
#define NUM_CHECKED_BYTES 0x80
#define NUM_FLAGS 3
#define FIELD_AFTER_BATTLE 0x2100
#define BATTLE_LOADS_FIELD 0x40000000
#define BATTLE_COUNTDOWN 0x20000000

enum { MODEL_HIGHWIND_WITH_CHOCOBO = 43 };
enum { PROGRESS_LEFT_MIDGAR = 1000, PROGRESS_AIRSHIP = 1200, PROGRESS_LATE = 1580, PROGRESS_REFITTED = 1620 };

#define PROGRESS (*(u16*)Savemap.memory_bank_1)
#define WORLD_FLAGS (*(u16*)&Savemap.memory_bank_1[0x1E])
#define COUNTDOWN_ON Savemap.memory_bank_1[0x5F]
#define ULTIMATE_WEAPON_DEFEATED (Savemap.memory_bank_1[0x7A] & 1)

// Memory bank 4 ends with the state of the world map
#define CRATER_CHANGED (Savemap.memory_bank_4[0x86] & 0x10)
#define SAVED_FLAGS ((s32*)&Savemap.memory_bank_4[0xE8])
#define SAVED_BRIDGES (*(s32*)&Savemap.memory_bank_4[0xF4])
#define SAVED_CAMERA (*(u16*)&Savemap.memory_bank_4[0xF8]) // angle, view and mode
#define SAVED_BRIDGE_BLOCKED (*(u16*)&Savemap.memory_bank_4[0xB6])
#define SAVED_NEXT_FLAG Savemap.memory_bank_4[0xFB]
#define SAVED_MODEL Savemap.memory_bank_4[0xFD]
#define SAVED_MAP Savemap.memory_bank_4[0xFE]
#define SAVED_CHECKSUM Savemap.memory_bank_4[0xFF]

#define PARTY_SIZE 3
#define NO_MEMBER 0xFF
#define MAP_PARTY (&Savemap.memory_bank_2[9])
#define IS_IN_PARTY(member)                                                                                            \
    (Savemap.memory_bank_2[9] == (member) || Savemap.memory_bank_2[10] == (member) ||                                  \
     Savemap.memory_bank_2[11] == (member))
enum { CLOUD, TIFA = 2, CID = 8 };

typedef struct {
    u16 x;
    u16 z;
} WorldFlag; // planted on the snow map to find the way

extern s32 g_WorldCharacterLoading;
extern s32 g_WorldHighwindRefitted;
extern s32 g_WorldExit;
extern s32 g_WorldExitField;
extern s32 g_WorldExitBattle;
extern s32 g_WorldCountdownOn;

void WmInitAllEntityStructs(WorldSavedActor* saved);
s16 WmGetRealCamRot(void);
void WmBuildPartyChangeLists(u32 before, u32 after);
s32 WmScriptIsDataInStoreStack(void);
void WmScriptSetFirstToStoreStack(u8 model);
void WmSetPcEntityModelId(s8 model);
void WmSyncPartyMembers(u8* slots, u8* next, s32 notify);
void WmRandomInit(u32 seed);
void WorldBridgesRestore(u32 state);
s32 WorldBridgesSave(void);
void WorldBridgeSetBlocked(s32 blocked);
void WmSnowReset(s16 flag);
s16 WmSnowGetNextFlag(void);
u8 WmScriptGetTopFromStoreStack(void);
void WorldActorsSave(void);
void WorldCountdownReset(void);
s16 WmGetActiveEntityTotalRot(void);

void WmAbortModelLoading(void) {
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

    if (PROGRESS >= PROGRESS_LEFT_MIDGAR) {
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

    if (PROGRESS >= PROGRESS_LEFT_MIDGAR) {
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

s32 WorldIsBeforeAirship(void) {
    u16 progress = PROGRESS;
    return progress >= PROGRESS_LEFT_MIDGAR && progress < PROGRESS_AIRSHIP;
}

s32 WorldGetSavedMap(void) { return SAVED_MAP; }

void WmReadSavemap(s32* exit, s32* field, s32 isNotSnow) {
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
        WmDebugError(2);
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
    WmSetCamView(view < 3 ? view : 0);
    if ((g_WorldExit == WORLD_EXIT_FIELD && g_WorldExitField == 0) || (u32)(g_WorldExit - WORLD_EXIT_BATTLE) < 2) {
        WmSetCamRot(SAVED_CAMERA & CAMERA_ANGLE_MASK);
    }
    WmSetCamMode(SAVED_CAMERA >> 14);
    WmSyncPartyMembers(&Savemap.memory_bank_2[9], Savemap.partyID, 0);
#ifdef RETAIL_JP
    WmRandomInit(Savemap.game_timer_fraction);
#else
    WmRandomInit(Savemap.time);
#endif
    WorldBridgesRestore(SAVED_BRIDGES);
    WorldBridgeSetBlocked(SAVED_BRIDGE_BLOCKED);
    WmInitAllEntityStructs((WorldSavedActor*)&Savemap.memory_bank_4[0xB8]);
    if (isNotSnow) {
        WORLD_FLAGS &= ~NO_BATTLES_MASK;
    } else {
        WmSnowReset(SAVED_NEXT_FLAG);
        if (g_WorldExit == WORLD_EXIT_BATTLE) {
            for (i = 0, flag = (WorldFlag*)SAVED_FLAGS; i < NUM_FLAGS; i++) {
                if (*(s32*)flag != 0) {
                    WmInsertInEntityStructList();
                    WmInitActiveEntityStruct(i + MODEL_FLAG);
                    position.vx = flag->x;
                    position.vy = 0;
                    position.vz = flag->z;
                    WmSetActiveEntityPos(&position);
                }
                flag++;
            }
        } else {
            for (i = NUM_FLAGS - 1, slot = SAVED_FLAGS + NUM_FLAGS - 1; i >= 0; i--) {
                *slot-- = 0;
            }
        }
    }
#ifndef RETAIL_JP
    WorldCountdownReset();
#endif
}

void WmWriteSavemap(void) {
    VECTOR position;
    s32* flag;
    s32 i;
    s32 sum;

    if (WmGetCameraView() == 0 && WmGetWmId() != WORLD_MAP_SNOW) {
        WmSetCamRot(0);
    }
    SAVED_CAMERA =
        (WmGetRealCamRot() & CAMERA_ANGLE_MASK) | ((WmGetCameraView() << 12) & 0x3000) | (WmGetCamMode() << 14);
    SAVED_MODEL = WmGetModelIdFromPcEntity();
    if (SAVED_MODEL == MODEL_HIGHWIND && WorldModelIsChocobo(WmScriptGetTopFromStoreStack() & 0xFF)) {
        SAVED_MODEL = MODEL_HIGHWIND_WITH_CHOCOBO;
    }
    WorldActorsSave();
    SAVED_MAP = WmGetWmId();
    SAVED_BRIDGES = WorldBridgesSave();
    SAVED_BRIDGE_BLOCKED = WorldBridgeIsBlocked();
    if (SAVED_MAP == WORLD_MAP_SNOW) {
        SAVED_NEXT_FLAG = WmSnowGetNextFlag();
        for (i = 0, flag = SAVED_FLAGS; i < NUM_FLAGS; i++, flag++) {
            if (WmSetActiveEntityWithModelId(i + MODEL_FLAG)) {
                WmGetPosFromActiveEntity(&position);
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

// Tells the caller of the module where the player goes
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
            flags |= BATTLE_COUNTDOWN;
        }
        *battle = flags;
#endif
    }
    WORLD_FLAGS |= NO_BATTLES_MASK;
    WmWriteSavemap();
}

// Puts the player back into the vehicle in which the map was left
void WorldRestoreVehicle(void) {
    u32 model;

    model = SAVED_MODEL;
    if (model >= MODEL_HIGHWIND) {
        if (model >= MODEL_HIGHWIND_WITH_CHOCOBO) {
            WmSetActiveEntityWithModelId(MODEL_CHOCOBO);
            WorldPlayerBoard();
            model = MODEL_HIGHWIND;
        }
        WmSetActiveEntityWithModelId(model);
        WorldPlayerBoard();
        WorldSetPlayerDirection(WmGetActiveEntityTotalRot());
    }
}

// The low byte tells which of the two entrances of the field is taken
void WmSetFieldToLoad(s32 field) {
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
    if (battle & BATTLE_LOADS_FIELD) {
        WmSetFieldToLoad(FIELD_AFTER_BATTLE);
    }
    g_WorldExit = WORLD_EXIT_BATTLE;
    g_WorldExitBattle = battle;
}

#ifndef RETAIL_JP
void WorldStartCountdown(s32 seconds) {
    // The cast keeps gcc from treating the later functions as if they used volatile data
    *(volatile s32*)&Savemap.countdown_timer_seconds = seconds;
    g_WorldCountdownOn = 1;
    COUNTDOWN_ON = 1;
}

void WorldCountdownReset(void) {
    g_WorldCountdownOn = 0;
    COUNTDOWN_ON = 0;
}
#endif

void WorldSetMenuToLoad(void) {
    g_WorldExit = WORLD_EXIT_MENU;
    g_WorldExitField = 0;
    g_WorldExitBattle = 0;
}

s32 WorldGetExitKind(void) { return g_WorldExit; }

s32 WorldGetExitField(void) { return g_WorldExitField; }

void WmSyncPartyMembers(u8* slots, u8* next, s32 notify) {
    s32 before;
    s32 after;
    s32 changed;
    s32 mask;
    u32 i;
    u8 id;

    before = (1 << slots[0]) | (1 << slots[1]) | (1 << slots[2]);
    after = (1 << next[0]) | (1 << next[1]) | (1 << next[2]);
    if (notify) {
        WmBuildPartyChangeLists(before, after);
    }
    changed = before & ~after;
    for (i = 0; i < PARTY_SIZE; i++) {
        mask = 1 << slots[i];
        if (changed & mask) {
            slots[i] = NO_MEMBER;
        }
    }
    changed = ~before & after;
    i = 0;
    for (id = 0; changed != 0; changed = (u32)changed >> 1, id++) {
        if (changed & 1) {
            for (; i < PARTY_SIZE; i++) {
                if (slots[i] == NO_MEMBER) {
                    break;
                }
            }
            if (i >= PARTY_SIZE) {
                return;
            }
            slots[i++] = id;
        }
    }
}

s32 WmGetPcCharModelIdFromParty(void) {
    if (!IS_IN_PARTY(CLOUD)) {
        if (!IS_IN_PARTY(TIFA)) {
            return IS_IN_PARTY(CID) ? MODEL_CID : MODEL_CLOUD;
        }
        return MODEL_TIFA;
    }
    return MODEL_CLOUD;
}

void WmSyncPartyAndPcModel(void) {
    void (*setModel)();
    s32 model;

    WmSyncPartyMembers(MAP_PARTY, Savemap.partyID, WmGetWmId() != WORLD_MAP_UNDERWATER);
    if (WmGetWmId() != WORLD_MAP_UNDERWATER) {
        model = WmGetPcCharModelIdFromParty() & 0xFF;
        setModel = WmScriptIsDataInStoreStack() ? WmScriptSetFirstToStoreStack : WmSetPcEntityModelId;
        setModel(model);
    }
}
