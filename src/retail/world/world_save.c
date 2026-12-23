//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define SAVED_CHUNKS_SUM 0x380 // these bytes of the first bank must add up to a multiple of 256
#define NUM_SAVED_WEAPONS 3
#define MODEL_FIRST_WEAPON 21
#define ENTRANCE_FLAGS 0x300
#define SAVED_WORLD_FLAGS (*(u16*)&Savemap.memory_bank_1[0x1E])
#define SAVED_PARTY (&Savemap.memory_bank_2[9])
#define SAVED_SOUND_TIMERS (*(s32*)&Savemap.memory_bank_4[0xF4])
#define SAVED_PROGRESS (*(u16*)&Savemap.memory_bank_4[0xB6])
#define SAVED_ACTORS (&Savemap.memory_bank_4[0xB8])
#define SAVED_WEAPONS (&Savemap.memory_bank_4[0xE8])
#define SAVED_CAMERA (*(u16*)&Savemap.memory_bank_4[0xF8]) // angle, view and map mode
#define SAVED_SNOW Savemap.memory_bank_4[0xFB]

#ifdef RETAIL_JP
#define RANDOM_SEED Savemap.game_timer_fraction
#else
#define RANDOM_SEED Savemap.time
#endif

enum { WORLD_FROM_FIELD, WORLD_FROM_BATTLE, WORLD_FROM_MENU };

extern s32 g_WorldExitKind;
extern s32 g_WorldExitTarget;

void WmSyncPartyMembers(u8* saved, u8* party, s32 store);
void WmRandomInit(s32 seed);
void WorldSoundRestoreTimers(u32 timers);
void WorldSetProgress(s32 progress);
void WmInitAllEntityStructs(u8* saved);
void WmSnowReset(s16 kind);
void WorldMenuResetRequest(void);

void WmReadSavemap(s32* source, s32* entrance, s32 isNotSnow) {
    VECTOR position;
    u16* saved;
    s32* slot;
    u32 view;
    s32 i;
    s32 sum;

    sum = 0;
    for (i = SAVED_CHUNKS_SUM; i < 0x400; i++) {
        sum += Savemap.memory_bank_1[i];
    }
    if (sum & 0xFF) {
        WmDebugError(2);
    }
    if (source != NULL) {
        g_WorldExitKind = *source;
    } else {
        g_WorldExitKind = 0;
    }
    if (entrance != NULL) {
        g_WorldExitTarget = *entrance;
    } else {
        g_WorldExitTarget = 0;
    }
    view = (SAVED_CAMERA >> 12) & 3;
    WmSetCamView(view < 3 ? view : 0);
    if ((g_WorldExitKind == WORLD_FROM_FIELD && g_WorldExitTarget == 0) || g_WorldExitKind == WORLD_FROM_BATTLE ||
        g_WorldExitKind == WORLD_FROM_MENU) {
        WmSetCamRot(SAVED_CAMERA & (FULL_TURN - 1));
    }
    WmSetCamMode(SAVED_CAMERA >> 14);
    WmSyncPartyMembers(SAVED_PARTY, Savemap.partyID, 0);
    WmRandomInit(RANDOM_SEED);
    WorldSoundRestoreTimers(SAVED_SOUND_TIMERS);
    WorldSetProgress(SAVED_PROGRESS);
    WmInitAllEntityStructs(SAVED_ACTORS);
    if (isNotSnow) {
        SAVED_WORLD_FLAGS &= ~ENTRANCE_FLAGS;
    } else {
        WmSnowReset(SAVED_SNOW);
        if (g_WorldExitKind == WORLD_FROM_BATTLE) {
            for (i = 0, saved = (u16*)SAVED_WEAPONS; i < NUM_SAVED_WEAPONS; i++) {
                if (*(s32*)saved != 0) {
                    WmInsertInEntityStructList();
                    WmInitActiveEntityStruct(i + MODEL_FIRST_WEAPON);
                    position.vx = saved[0];
                    position.vy = 0;
                    position.vz = saved[1];
                    WmSetActiveEntityPos(&position);
                }
                saved += 2;
            }
        } else {
            for (i = NUM_SAVED_WEAPONS - 1, slot = (s32*)SAVED_WEAPONS + i; i >= 0; i--) {
                *slot-- = 0;
            }
        }
    }
#ifndef RETAIL_JP
    WorldMenuResetRequest();
#endif
}
