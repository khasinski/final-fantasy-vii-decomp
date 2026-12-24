//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define SHORT_PRESS 15 // frames
// one bit for each terrain on which the player can get off
#ifdef RETAIL_JP
#define TERRAINS_CHOCOBO_STOPS 0x231B0F03
#else
#define TERRAINS_CHOCOBO_STOPS 0x221B0F03
#endif
#define TERRAINS_BRONCO_STOPS 0x70
#define TERRAINS_BUGGY_STOPS 0x221B0F83
#define ANIMATION_ON_CHOCOBO 2 // of the rider who gets off, until the script changes it

#define NUM_STORED_MODELS 8

extern u8 g_WorldStoredModels[NUM_STORED_MODELS]; // of the player before getting on
extern u8* g_WorldStoredModelsEnd;
extern s32 g_WorldBroncoFlies;
extern s32 g_WorldEnterState;
extern s32 g_WorldEnterDelay; // always 0
extern s32 g_WorldEnterHeld; // frames for which the button is held

void WorldSetBoarding(s32 boarding);
void WorldEffectStartGrowing(void);
s16 WmGetPcEntityTotalRot(void);
void WmUnlinkPcEntityFromAll(void);
void WorldPlayerRemoveRider(void);
void WmSetCollidingActorAsActiveEntity(void);
s32 WorldIsBeforeAirship(void);
void WmGetPos2FromActiveEntity(VECTOR* position);
void WorldEncounterDelay(void);
void WmScriptDisableForPcEntity(s32 disabled);
void WorldSetCameraRoll(s32 roll);
s32 WorldActorIsChocobo(void);
void WorldActorPutDownRider(void);
void WmSetActiveEntityAnimId(s8 animation);
void WorldStoreChocoboPosition(VECTOR* position);
void WmLinkPcToActiveEntity(void);
void WmUiMapRestoreMode(void);

#define IS_BUTTON_HELD(buttons)                                                                                        \
    (!WorldIsPlayerOnChocobo() ? (buttons) & PAD_CROSS : (buttons) & (PAD_ARROWS | PAD_CROSS))

void WorldPlayerEnterInit(void) {
    g_WorldEnterState = ENTER_NONE;
    g_WorldEnterDelay = 0;
    g_WorldStoredModelsEnd = g_WorldStoredModels;
    g_WorldBroncoFlies = 0;
    g_WorldEnterHeld = 0;
}

// Moves the player away from the vehicle: 300 to the side, or forward from the Tiny Bronco and the submarine.
// Only these use the distance, 0 is a usual one
void WmMovePcEntityByDistance(s32 distance) {
    SVECTOR step;
    s32 model;

    WorldPlayerStepBack();
    WmSetPcEntityAsActiveEntity();
    step.vx = step.vy = 0;
    model = WmGetModelIdFromPcEntity();
    if (model == MODEL_TINY_BRONCO || model == MODEL_SUBMARINE) {
        step.vz = distance != 0 ? distance : WorldPlayerIsFlying() ? 100 : 800;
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

// Gets on the active actor, or takes off with the Tiny Bronco
void WorldPlayerBoard(void) {
    VECTOR position;

    if (WmGetModelIdFromPcEntity() == MODEL_TINY_BRONCO && g_WorldBroncoFlies) {
        WorldPlayerSetFlying(1);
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
        WorldPlayerRemoveRider();
        WmUnlinkPcEntityFromAll();
        WmSetActiveEntityAsPcEntity();
        switch (WmGetModelIdFromPcEntity()) {
        case MODEL_HIGHWIND:
            WorldPlayerSetFlying(1);
            WorldSetBoarding(1);
            WorldEffectStartGrowing();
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
        return terrain == TERRAIN_GRASS;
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
            if (model == MODEL_HIGHWIND || (model == MODEL_TINY_BRONCO && WorldPlayerIsFlying())) {
                WorldSetBoarding(-1);
            } else {
                WorldSetInputOn(0, INPUT_OFF_BOARDING);
            }
            g_WorldEnterState = ENTER_REQUESTED;
            if (model == MODEL_HIGHWIND || model == MODEL_WILD_CHOCOBO) {
                WmScriptDisableForPcEntity(1);
            }
        }
        if (WmGetPcEntityTerrainId() == TERRAIN_CRATER) {
            WorldStartEvent(EVENT_ENTER_CRATER);
        }
    }
}

void WorldPlayerStartLeaving(void) { g_WorldEnterState = ENTER_REQUESTED; }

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
            WmSetCollidingActorAsActiveEntity();
#endif
            WorldPlayerBoard();
        } else if (WorldIsInputOn() && !IS_BUTTON_HELD(buttons) && g_WorldEnterHeld > 0 &&
                   g_WorldEnterHeld < SHORT_PRESS &&
                   (!WmIsPcEntityModelInMask(MODEL_SUBMARINE_MASK) ||
                    WmGetPcEntityTerrainId() == TERRAIN_INLET)) {
            WorldPlayerGetOff();
        } else if (g_WorldEnterState == ENTER_REQUESTED) {
            g_WorldEnterState = ENTER_LEAVES;
        } else if (g_WorldEnterState == ENTER_LEAVES) {
            g_WorldEnterState = ENTER_NONE;
            WmSetPcEntityAsActiveEntity();
            model = WmGetModelIdFromActiveEntity();
            WmGetPosFromActiveEntity(&position);
            WmGetPos2FromActiveEntity(&previous);
            WorldSetInputOn(1, INPUT_OFF_BOARDING);
            if (position.vx != previous.vx || position.vz != previous.vz) {
                WorldEncounterDelay();
                if (fromHighwind) {
                    WorldPlayerSetFlying(0);
                    WmScriptDisableForPcEntity(0);
                }
                WorldActorStepBack();
                WorldSetCameraRoll(0);
                if (model == MODEL_TINY_BRONCO && WorldPlayerIsFlying()) {
                    WorldPlayerSetFlying(0);
                } else {
                    if (model == MODEL_WILD_CHOCOBO) {
                        WmScriptDisableForPcEntity(0);
                    }
                    WorldActorStartScript(model, FUNCTION_LEFT);
                    if (model == MODEL_WILD_CHOCOBO) {
                        WmScriptDisableForPcEntity(1);
                    }
                    if (WorldActorIsChocobo()) {
                        direction = WmGetRotBetweenPoints(&previous, &position) - FULL_TURN / 4;
                        WmSetActiveEntityDirectionAndRot(direction);
                        WmScriptPopFromStoreStack();
                        WorldActorPutDownRider();
                        if (model < MODEL_FIRST_CHOCOBO) {
                            WmSetActiveEntityAsPcEntity();
                        }
                        WmSetActiveEntityAnimId(ANIMATION_ON_CHOCOBO);
                        WmSetActiveEntityDirectionAndRot(direction);
                        PlayMusicTrack(MUSIC_OVERWORLD);
                        WorldSetInputOn(0, INPUT_OFF_CHOCOBO);
                        if (model == MODEL_WILD_CHOCOBO) {
                            WorldTrackRequestRestart();
                        } else if (model >= MODEL_FIRST_CHOCOBO) {
                            WmSetActiveEntityWithModelId(WmGetPcCharModelIdFromParty());
                            WmSetActiveEntityAsPcEntity();
                        }
                        WorldStoreChocoboPosition(&position);
                    } else {
                        WmInsertInEntityStructList();
                        rider = WmScriptPopFromStoreStack();
                        if (WorldModelIsChocobo(rider)) {
                            WmInitActiveEntityStruct(WmScriptGetTopFromStoreStack());
                            WmSetActiveEntityAsPcEntity();
                            WmInsertInEntityStructList();
                            WmInitActiveEntityStruct(rider);
                            WmLinkPcToActiveEntity();
                        } else {
                            WmInitActiveEntityStruct(rider);
                            WmSetActiveEntityAsPcEntity();
                            if (fromHighwind) {
                                WmUiMapRestoreMode();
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
                if (fromHighwind || (WmGetModelIdFromPcEntity() == MODEL_TINY_BRONCO && WorldPlayerIsFlying())) {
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
