#ifndef WORLD_MOVEMENT_H
#define WORLD_MOVEMENT_H

#include "world_private.h"

#define NUM_STORED_MODELS 8

extern s32 g_WorldInputDelay; // always 0
extern s32 g_WorldInputOn;
extern s32 g_WorldPlayerDirection;
extern s32 g_WorldInputReason;
extern s32 g_WorldMapLoadingOn;
extern s32 g_WorldPlayerReady;
extern s32 g_WorldPlayerStep;
extern s32 g_WorldPlayerStepDistance;
extern s32 g_WorldDiveSpeed;
extern s32 g_WorldRise; // 0 on the ground to 256 at the height of the flight
extern s32 g_WorldRiseSpeed;

extern s32 g_WorldPitch;
extern u32 g_WorldLastButtons;
extern s16 g_WorldDirection;
extern s16 g_WorldFlightSpeed;

extern u8 g_WorldStoredModels[NUM_STORED_MODELS]; // of the player before getting on
extern u8* g_WorldStoredModelsEnd;
extern s32 g_WorldBroncoFlies;
extern s32 g_WorldEnterState;
extern s32 g_WorldEnterDelay; // always 0
extern s32 g_WorldEnterHeld;  // frames for which the button is held

extern s32 g_WorldPaletteDistance;
extern s32 g_WorldCenterDistance;
extern WorldTriangle* g_WorldPlayerDrawnTriangle;
extern s32 g_WorldBridgeBlocked; // frames left
extern s32 g_WorldProbeSide;     // to which the player turns first when the way is not free
extern s32 g_WorldProbeFrames;   // since the side changed
extern VECTOR g_WorldPlayerPosition;

// world_buttons.c
void WorldSetInputOn(s32 on, s32 reason);
s32 WorldIsInputOn(void);
void WorldHandleButtons(void);

// world_enter.c
void WorldPlayerEnterInit(void);
void WorldMovePcEntityByDistance(s32 distance);
void WorldScriptPushToStoreStack(u8 model);
u8 WorldScriptGetTopFromStoreStack(void);
void WorldScriptSetFirstToStoreStack(u8 model);
s32 WorldScriptIsDataInStoreStack(void);
void WorldPlayerBoard(void);
void WorldPlayerGetOff(void);
void WorldPlayerStartLeaving(void);
void WorldPlayerEnter(s32 active);
s32 WorldGetEnterState(void);
void WorldSetBroncoFlies(s32 flies);

// world_move.c
s32 WorldBridgeIsBlocked(void);
void WorldBridgeSetBlocked(s32 frames);
void WorldMapLoadingInit(void);
void WorldAbortMapLoadingWrapper(void);
void WorldAbortMapLoading(void);
void WorldResumeMapLoading(void);
void WorldUpdateStreamingAndPlayer(s16 angle, s32 isDrawn);
void WorldTrackRequestRestart(void);
s32 WorldPlayerIsReady(void);
s32 IsChunkLoaded(s16 x, s16 z);

#endif
