//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define PAD_MOVES (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT)
#define SHORT_PRESS 15 // frames
#define TERRAIN_UNDERWATER_GATE 18
#define TERRAIN_NO_LANDING 27
#define EVENT_NO_LANDING 9
// one bit for each terrain on which the player can get off
#ifdef RETAIL_JP
#define TERRAINS_CHOCOBO_STOPS 0x231B0F03
#else
#define TERRAINS_CHOCOBO_STOPS 0x221B0F03
#endif
#define TERRAINS_BRONCO_STOPS 0x70
#define TERRAINS_BUGGY_STOPS 0x221B0F83
#define MODEL_SUBMARINE_MASK 0x2000
#define MODEL_FIRST_CHOCOBO 41
#define SCRIPT_LEAVE 5
#define SOUND_TINY_BRONCO 493
#define SOUND_BUGGY 492
#define MUSIC_CHOCOBO 2
#define MUSIC_OVERWORLD 1
#define MUSIC_HIGHWIND 3
#define ANIMATION_CHOCOBO_LEAVES 2

#define FIRST_LATE_TRACK 6 // the music of the last days goes on
#define NUM_STORED_MODELS 8

extern u8 g_WorldStoredModels[NUM_STORED_MODELS]; // of the player before getting on
extern u8* g_WorldStoredModelsEnd;
extern s32 g_WorldBroncoFlies;
extern s32 g_WorldEnterState;
extern s32 g_WorldEnterDelay;
extern s32 g_WorldEnterHeld; // frames for which the button is held

s32 WorldGetBoarding(void);
void WorldSetBoarding(s32 boarding);
s32 WorldIsInputOn(void);
void ResetEffectState(void);
s32 WmGetCurrentMusicTrack(void);
s16 WmGetPcEntityTotalRot(void);
s32 WmIsActiveEntitySeparateFromPcEntity(void);
void WmMoveActiveEntity(s32 x, s32 z);
void WmUnlinkPcEntityFromAll(void);
void WmUnlinkPcLinkedEntityFromAll(void);
void WorldActorSelectTouched(void);
s32 WorldIsBeforeAirship(void);
void WmGetPos2FromActiveEntity(VECTOR* position);
void WorldEncounterDelay(void);
void WmScriptDisableForPcEntity(s32 disabled);
void WorldSetCameraRoll(s32 roll);
s32 WorldActorIsChocobo(void);
s16 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to);
void WorldActorPutDownRider(void);
void WmSetActiveEntityAnimId(s8 animation);
void WorldStoreChocoboPosition(VECTOR* position);
void WmLinkPcToActiveEntity(void);
void WorldMapViewRestore(void);

#define IS_BUTTON_HELD(buttons)                                                                                        \
    (!WorldIsPlayerOnChocobo() ? (buttons) & PAD_CROSS : (buttons) & (PAD_MOVES | PAD_CROSS))

void WorldPlayerEnterInit(void) {
    g_WorldEnterState = ENTER_NONE;
    g_WorldEnterDelay = 0;
    g_WorldStoredModelsEnd = g_WorldStoredModels;
    g_WorldBroncoFlies = 0;
    g_WorldEnterHeld = 0;
}

// Moves the player away from the vehicle, to the side unless it is a ship. No distance: a usual one
void WmMovePcEntityByDistance(s32 distance) {
    SVECTOR step;
    s32 model;

    WorldPlayerStepBack();
    WmSetPcEntityAsActiveEntity();
    step.vx = step.vy = 0;
    model = WmGetModelIdFromPcEntity();
    if (model == MODEL_TINY_BRONCO || model == MODEL_SUBMARINE) {
        step.vz = distance != 0 ? distance : WmIsPcEntityPosNeedRecalculation() ? 100 : 800;
        WmRotateVectorByYAngle(&step, WmGetPcEntityTotalRot());
    } else {
        step.vz = 300;
        WmRotateVectorByYAngle(&step, WmGetPcEntityTotalRot() + FULL_TURN / 4);
    }
    WmMoveActiveEntity(step.vx, step.vz);
}

void WmScriptPushToStoreStack(u8 model) {
    if (g_WorldStoredModelsEnd < &g_WorldStoredModels[NUM_STORED_MODELS]) {
        *g_WorldStoredModelsEnd++ = model;
    }
}

u8 WmScriptPopFromStoreStack(void) {
    return g_WorldStoredModels < g_WorldStoredModelsEnd ? *--g_WorldStoredModelsEnd : 0;
}

u8 WmScriptGetTopFromStoreStack(void) {
    return g_WorldStoredModels < g_WorldStoredModelsEnd ? g_WorldStoredModelsEnd[-1] : 0;
}

void WmScriptSetFirstToStoreStack(u8 model) { g_WorldStoredModels[0] = model; }

s32 WmScriptIsDataInStoreStack(void) { return g_WorldStoredModels < g_WorldStoredModelsEnd; }

// Gets on the active actor
void WorldPlayerBoard(void) {
    VECTOR position;

    if (WmGetModelIdFromPcEntity() == MODEL_TINY_BRONCO && g_WorldBroncoFlies) {
        WorldPlayerSetHidden(1);
        WorldSetBoarding(1);
        return;
    }
    if (WmIsActiveEntitySeparateFromPcEntity()) {
        WmGetPosFromActiveEntity(&position);
        WorldCameraFollow(&position, WmGetModelIdFromActiveEntity() == MODEL_HIGHWIND ? -1 : 1);
        WmScriptPushToStoreStack(WmGetModelIdFromPcEntity());
        if (WorldActorIsChocobo()) {
            WmLinkPcToActiveEntity();
            PlayMusicTrack(MUSIC_CHOCOBO);
            return;
        }
        WmUnlinkPcLinkedEntityFromAll();
        WmUnlinkPcEntityFromAll();
        WmSetActiveEntityAsPcEntity();
        switch (WmGetModelIdFromPcEntity()) {
        case MODEL_HIGHWIND:
            WorldPlayerSetHidden(1);
            WorldSetBoarding(1);
            ResetEffectState();
            if (WmGetCurrentMusicTrack() < FIRST_LATE_TRACK) {
                PlayMusicTrack(WorldIsBeforeAirship() ? MUSIC_OVERWORLD : MUSIC_HIGHWIND);
            }
            break;
        case MODEL_BUGGY:
            ToggleAmbientSound(SOUND_BUGGY);
            break;
        }
    }
}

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
        if (WmGetPcEntityTerrainId() == TERRAIN_NO_LANDING) {
            WorldStartEvent(EVENT_NO_LANDING);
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
            WorldPlayerBoard();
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
                            WorldTrackRequestRestart();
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

s32 WorldGetEnterState(void) { return g_WorldEnterState; }

void WorldSetBroncoFlies(s32 flies) { g_WorldBroncoFlies = flies; }
