//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define PAD_MOVES (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)
#define SHORT_PRESS 15 // frames
#define TERRAIN_UNDERWATER_GATE 18
#define TERRAIN_BEACH_EVENT 27
#define EVENT_BEACH 9
// one bit for each terrain on which the player can get off
#ifdef RETAIL_JP
#define TERRAINS_CHOCOBO_STOPS 0x231B0F03
#else
#define TERRAINS_CHOCOBO_STOPS 0x221B0F03
#endif
#define TERRAINS_BRONCO_STOPS 0x70
#define TERRAINS_BUGGY_STOPS 0x221B0F83
#define MODEL_SUBMARINE_MASK 0x2000
#define MODEL_WILD_CHOCOBO 4
#define MODEL_FIRST_CHOCOBO 41
#define SCRIPT_LEAVE 5
#define SOUND_TINY_BRONCO 493
#define SOUND_BUGGY 492
#define MUSIC_CHOCOBO 2
#define MUSIC_OVERWORLD 1
#define ANIMATION_CHOCOBO_LEAVES 2

extern s32 g_WorldEnterState;
extern s32 g_WorldEnterDelay;
extern s32 g_WorldEnterHeld; // frames for which the button is held

s32 WorldGetBoarding(void);
void WorldSetBoarding(s32 boarding);
s32 WorldIsInputOn(void);
void WorldActorBoard(void);
void WorldActorSelectTouched(void);
void WmGetPos2FromActiveEntity(VECTOR* position);
void WorldEncounterDelay(void);
void WmScriptDisableForPcEntity(s32 disabled);
void WorldSetCameraRoll(s32 roll);
s32 WorldActorIsChocobo(void);
s32 WorldModelIsChocobo(u8 model);
s16 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to);
s32 WmScriptPopFromStoreStack(void);
s32 WmScriptGetTopFromStoreStack(void);
void WorldActorPutDownRider(void);
void WmSetActiveEntityAnimId(s8 animation);
void WorldStoreChocoboPosition(VECTOR* position);
void WmLinkPcToActiveEntity(void);
void WorldMapViewRestore(void);
void WorldCameraFollow(VECTOR* position, s32 mode);

#define IS_BUTTON_HELD(buttons)                                                                                        \
    (!WorldIsPlayerOnChocobo() ? (buttons) & PAD_CROSS : (buttons) & (PAD_MOVES | PAD_CROSS))

s32 WorldPlayerCanGetOff(void) {
    s32 terrain = WmGetPcEntityTerrainId();

    if (WorldIsPlayerOnChocobo()) {
        return (TERRAINS_CHOCOBO_STOPS >> terrain) & 1;
    }
    switch (WmGetModelIdFromPcEntity()) {
    case MODEL_HIGHWIND:
        return terrain == 0;
    case MODEL_TINY_BRONCO:
        return (TERRAINS_BRONCO_STOPS >> terrain) & 1;
    case MODEL_BUGGY:
        return (TERRAINS_BUGGY_STOPS >> terrain) & 1;
    case MODEL_SUBMARINE:
        return 1;
    }
    return 0;
}

void WorldPlayerGetOff(void) {
    s32 model = WmGetModelIdFromPcEntity();

    if (g_WorldEnterState == ENTER_NONE) {
        if (WorldPlayerCanGetOff()) {
            if (model == MODEL_HIGHWIND || (model == MODEL_TINY_BRONCO && WmIsPcEntityPosNeedRecalculation())) {
                WorldSetBoarding(-1);
            } else {
                WmFadeOut(0, 2);
            }
            g_WorldEnterState = ENTER_FADES;
            if (model == MODEL_HIGHWIND || model == MODEL_WILD_CHOCOBO) {
                WmScriptDisableForPcEntity(1);
            }
        }
        if (WmGetPcEntityTerrainId() == TERRAIN_BEACH_EVENT) {
            WorldStartEvent(EVENT_BEACH);
        }
    }
}

void WorldPlayerStartLeaving(void) { g_WorldEnterState = ENTER_FADES; }

// Gets on or off what the player stands next to. Runs in each frame, active is set by the scripts.
void WorldPlayerEnter(s32 active) {
    VECTOR position;
    VECTOR previous;
    s16 direction;
    s32 rider;
    s32 model;
    s32 fromHighwind;
    s32 buttons;

    fromHighwind = WmGetModelIdFromPcEntity() == MODEL_HIGHWIND;
    if (g_WorldEnterDelay != 0) {
        g_WorldEnterDelay--;
        return;
    }
    if (WorldGetBoarding() == 0 && WmGetWmId() != WORLD_MAP_SNOW) {
        buttons = InputReadPads();
        if (g_WorldEnterState == ENTER_NONE && active == 1) {
#ifdef RETAIL_JP
            WorldActorSelectTouched();
#endif
            WorldActorBoard();
        } else if (WorldIsInputOn() && !IS_BUTTON_HELD(buttons) && g_WorldEnterHeld > 0 &&
                   g_WorldEnterHeld < SHORT_PRESS &&
                   (!WmIsPcEntityModelInMask(MODEL_SUBMARINE_MASK) ||
                    WmGetPcEntityTerrainId() == TERRAIN_UNDERWATER_GATE)) {
            WorldPlayerGetOff();
        } else if (g_WorldEnterState == ENTER_FADES) {
            g_WorldEnterState = ENTER_LEAVES;
        } else if (g_WorldEnterState == ENTER_LEAVES) {
            g_WorldEnterState = ENTER_NONE;
            WmSetPcEntityAsActiveEntity();
            model = WmGetModelIdFromActiveEntity();
            WmGetPosFromActiveEntity(&position);
            WmGetPos2FromActiveEntity(&previous);
            WmFadeOut(1, 2);
            if (position.vx != previous.vx || position.vz != previous.vz) {
                WorldEncounterDelay();
                if (fromHighwind) {
                    WorldPlayerSetHidden(0);
                    WmScriptDisableForPcEntity(0);
                }
                WorldActorStepBack();
                WorldSetCameraRoll(0);
                if (model == MODEL_TINY_BRONCO && WmIsPcEntityPosNeedRecalculation()) {
                    WorldPlayerSetHidden(0);
                } else {
                    if (model == MODEL_WILD_CHOCOBO) {
                        WmScriptDisableForPcEntity(0);
                    }
                    WorldActorStartScript(model, SCRIPT_LEAVE);
                    if (model == MODEL_WILD_CHOCOBO) {
                        WmScriptDisableForPcEntity(1);
                    }
                    if (WorldActorIsChocobo()) {
                        direction = WmGetRotFromEntityToEntity(&previous, &position) - FULL_TURN / 4;
                        WmSetActiveEntityDirectionAndRot(direction);
                        WmScriptPopFromStoreStack();
                        WorldActorPutDownRider();
                        if (model < MODEL_FIRST_CHOCOBO) {
                            WmSetActiveEntityAsPcEntity();
                        }
                        WmSetActiveEntityAnimId(ANIMATION_CHOCOBO_LEAVES);
                        WmSetActiveEntityDirectionAndRot(direction);
                        PlayMusicTrack(MUSIC_OVERWORLD);
                        WmFadeOut(0, 6);
                        if (model == MODEL_WILD_CHOCOBO) {
                            WorldReloadChunks();
                        } else if (model >= MODEL_FIRST_CHOCOBO) {
                            WmSetActiveEntityWithModelId(WmGetPcCharModelIdFromParty());
                            WmSetActiveEntityAsPcEntity();
                        }
                        WorldStoreChocoboPosition(&position);
                    } else {
                        WmInsertInEntityStructList();
                        rider = WmScriptPopFromStoreStack() & 0xFF;
                        if (WorldModelIsChocobo(rider)) {
                            WmInitActiveEntityStruct(WmScriptGetTopFromStoreStack() & 0xFF);
                            WmSetActiveEntityAsPcEntity();
                            WmInsertInEntityStructList();
                            WmInitActiveEntityStruct(rider);
                            WmLinkPcToActiveEntity();
                        } else {
                            WmInitActiveEntityStruct(rider);
                            WmSetActiveEntityAsPcEntity();
                            if (fromHighwind) {
                                WorldMapViewRestore();
                            }
                        }
                        WmSetPcEntityPosAndAltPos(&position);
                        if (WorldIsPlayerOnChocobo()) {
                            PlayMusicTrack(MUSIC_CHOCOBO);
                        } else {
                            PlayMusicTrack(MUSIC_OVERWORLD);
                        }
                        if (model == MODEL_BUGGY) {
                            ToggleAmbientSound(-SOUND_BUGGY);
                        } else if (model == MODEL_TINY_BRONCO) {
                            ToggleAmbientSound(-SOUND_TINY_BRONCO);
                        }
                        WorldCameraFollow(&position, 1);
                    }
                }
            } else {
                if (WmGetModelIdFromPcEntity() == MODEL_HIGHWIND || WmGetModelIdFromPcEntity() == MODEL_WILD_CHOCOBO) {
                    WmScriptDisableForPcEntity(0);
                }
                if (fromHighwind ||
                    (WmGetModelIdFromPcEntity() == MODEL_TINY_BRONCO && WmIsPcEntityPosNeedRecalculation())) {
                    WorldSetBoarding(1);
                }
            }
        }
        if (buttons & PAD_CROSS) {
            g_WorldEnterHeld++;
            return;
        }
        g_WorldEnterHeld = 0;
    }
}
