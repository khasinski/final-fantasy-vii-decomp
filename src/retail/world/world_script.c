//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define CHUNK_MASK 0x1FFF
#define NUM_POINTS 3

enum {
    SCRIPT_ADD_ACTOR = 0x300,
    SCRIPT_SELECT_PLAYER = 0x302,
    SCRIPT_SET_SPEED = 0x303,
    SCRIPT_SET_DIRECTION = 0x304,
    SCRIPT_SET_WAIT = 0x305,
    SCRIPT_WAIT_MOVING = 0x306,
    SCRIPT_SET_CONTROL = 0x307,
    SCRIPT_SET_CHUNK = 0x308,
    SCRIPT_SET_POSITION = 0x309,
    SCRIPT_SET_SINK_SPEED = 0x30A,
    SCRIPT_SET_OFFSET = 0x30B,
    SCRIPT_ENTER_ACTOR = 0x30C,
    SCRIPT_STEP_BACK = 0x30D,
    SCRIPT_SET_ANIMATION = 0x30E,
    SCRIPT_SELECT_LIGHT = 0x310,
    SCRIPT_SET_LIGHT_CHUNK = 0x311,
    SCRIPT_SET_LIGHT_POSITION = 0x312,
    SCRIPT_SET_LIGHT_COLOR = 0x313,
    SCRIPT_SET_LIGHT_RANGE = 0x314,
    SCRIPT_SET_SKY_TOP = 0x315,
    SCRIPT_SET_SKY_BOTTOM = 0x316,
    SCRIPT_START_BATTLE = 0x317,
    SCRIPT_ENTER_FIELD = 0x318,
    SCRIPT_SET_MAP_VIEW = 0x319,
    SCRIPT_REMOVE_ACTOR = 0x31A,
    SCRIPT_SET_CAMERA_MODE = 0x31C,
    SCRIPT_PLAY_SOUND = 0x31D,
    SCRIPT_TURN_CAMERA = 0x31E,
    SCRIPT_SET_CAMERA_TURN_SPEED = 0x31F,
    SCRIPT_START_ZOLOM = 0x320,
    SCRIPT_FACE_LIGHT = 0x321,
    SCRIPT_SET_WINDOW = 0x324,
    SCRIPT_SHOW_MESSAGE = 0x325,
    SCRIPT_SHOW_QUESTION = 0x326,
    SCRIPT_WAIT_ANSWER = 0x327,
    SCRIPT_SET_FACING = 0x328,
    SCRIPT_SET_CAMERA_ZOOM_SPEED = 0x329,
    SCRIPT_SET_CAMERA_TILT_SPEED = 0x32A,
    SCRIPT_SET_ENCOUNTERS = 0x32B,
    SCRIPT_SET_WINDOW_MODE = 0x32C,
    SCRIPT_WAIT_WINDOW_READY = 0x32D,
    SCRIPT_WAIT_WINDOW_CLOSED = 0x32E,
    SCRIPT_SET_CAMERA_ANGLE = 0x32F,
    SCRIPT_SELECT_ACTOR = 0x330,
    SCRIPT_ENTER_VEHICLE = 0x331,
    SCRIPT_START_BRIDGE = 0x332,
    SCRIPT_FACE_ACTOR = 0x333,
    SCRIPT_WAIT_CALLED = 0x334,
    SCRIPT_LEAVE_VEHICLE = 0x335,
    SCRIPT_SET_FAST_SPEED = 0x336,
    SCRIPT_SET_CONTROL_MODE = 0x337,
    SCRIPT_SHOW_ACTOR = 0x338,
    SCRIPT_HIDE_ACTOR = 0x339,
    SCRIPT_SET_FALL_SPEED = 0x33A,
    SCRIPT_FADE_OUT = 0x33B,
    SCRIPT_LEAVE_UNDERWATER = 0x33C,
    SCRIPT_REQUEST_FIELD = 0x33D,
    SCRIPT_PLAY_MUSIC = 0x33E,
    SCRIPT_RELOAD_CHUNKS = 0x33F,
    SCRIPT_START_TRACK = 0x340,
    SCRIPT_WAIT_TRACK = 0x341,
    SCRIPT_WAIT_TRACK_MOVES = 0x342,
    SCRIPT_RIDE_ACTOR = 0x343,
    SCRIPT_STORE_POINT = 0x344,
    SCRIPT_FACE_POINT = 0x345,
    SCRIPT_SET_MODEL = 0x346,
    SCRIPT_MOVE_TO_ACTOR = 0x347,
    SCRIPT_FADE_IN = 0x348,
    SCRIPT_SET_PROGRESS = 0x349,
    SCRIPT_START_EFFECT = 0x34A,
    SCRIPT_SET_CHOCOBO_KIND = 0x34B,
    SCRIPT_SET_SUBMARINE_COLOR = 0x34C,
    SCRIPT_START_SMOKE = 0x34D,
    SCRIPT_STOP_SMOKE = 0x34E,
    SCRIPT_SET_HEIGHT = 0x34F,
    SCRIPT_SET_METEOR = 0x350,
    SCRIPT_SET_MUSIC_VOLUME = 0x351,
    SCRIPT_SET_SHAKING = 0x352,
    SCRIPT_RESTORE_POSITION = 0x353,
    SCRIPT_SET_ENTERABLE = 0x354,
    SCRIPT_START_COUNTDOWN = 0x355
};

extern WorldActor* g_WorldActiveActor;
extern WorldActor* g_WorldScriptActor;
extern s32 g_WorldScriptMoved; // only one step in each frame
extern s32 g_WorldScriptSkipsWaits;
extern VECTOR g_WorldScriptPoints[NUM_POINTS];
extern VECTOR g_WorldSavedPosition;

s32 WmScriptPopStack(void);
void WmScriptPushToStoreStack(u8 value);
WorldActor* WmInsertInEntityStructList(void);
void WmInitActiveEntityStruct(s32 model);
void WmUnlinkEntityFromAll(WorldActor* actor);
void WmUnlinkActiveEntityFromAll(void);
void WmSetActiveEntityAsPcEntity(void);
void WorldActorStartScript(s32 model, s32 script);
void WorldSetPlayerDirection(s16 direction);
s16 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to);
void WmSetPcEntityPosAndAltPos(VECTOR* position);
void WorldActorStepBack(void);
s32 WmIsActiveEntitySeparateFromPcEntity(void);
void WorldPlayerEnter(s32 active);
void WmSetFadeIn(s32 speed, s32 kind);
void WorldLightSelect(u32 index, s32 kind);
void WmSetActivePointMeshCoords(u32 x, u32 z);
void WmSetActivePointCoordsInMesh(s32 x, s32 z);
void WmSetActivePointColour(s32 r, s32 g, s32 b);
void WorldLightSetNear(s32 distance);
void WorldLightSetFar(s32 distance);
void WmSetActivePointSkyColour(s32 r, s32 g, s32 b);
void WorldLightSetSkyBottom(s32 r, s32 g, s32 b);
void WorldSetCameraMode(s32 mode);
void WmSetDesiredCamRot(s32 angle);
void WmSetCamRot(s32 angle);
void WorldSetCameraTurnSpeed(s32 speed);
void WorldSetCameraZoomSpeed(s32 speed);
void WorldSetCameraTiltSpeed(s32 speed);
void WmSetShaking(s32 on);
void WorldPlaySound(u32 sound);
void WorldZolomStart(void);
void WorldSetMusicForced(s32 on);
void PlayMusicTrack(s32 track);
void WorldStartBattle(s32 scene);
void WorldStartCountdown(s32 seconds);
void WorldSetEncounters(s32 on);
void WorldEnterField(s32 field);
void WmRequestFieldLoad(s32 field);
void WmSetCamViewAndMode(s32 view);
void WorldPlayerEnterVehicle(void);
void WorldPlayerLeaveVehicle(void);
void WorldBridgeSetState(s32 state);
void WorldSetControlMode(s32 mode);
void WorldSetChocoboKind(s32 kind);
void WmApplyModelLightingById(s16 model, s16 light);
s16 WorldGetDirectionToLight(VECTOR* position);
void WmSetWorldProgress(s32 progress);
void WorldEffectStart(WorldActor* actor, s32 kind);
void WorldSmokeStart(s32 slot, s32 model, s32 kind, s32 interval);
void WorldSmokeStop(s32 slot);
void WorldSetMeteorVisible(s32 on);
void WmSetMusicVolume(u32 volume);
void WmDialogSetPosAndSizeForId0(RECT* window);
void WmDialogSetModeAndPermanencyForId0(s32 mode, s32 permanent);
void WmDialogSetMessageToShowForId0(s16 message);
void WmDialogSetAskToShowForId0(s16 message, s16 first, s16 last);
s16 WmDialogGetAskResult(void);
s32 WmDialogSetWindowWithId0ToClose(void);
s32 WmDialogIsWindowWithId0Showing(void);
void WorldReloadChunks(void);
s32 WorldTrackGetState(void);
s32 WorldTrackIsMoving(void);
void WorldTrackStart(s32 track);
void WmMoveActiveEntity(s32 x, s32 z);

// Runs one of the commands 0x300 to 0x355 of the scripts; returns 1 when the script has to wait
s32 WmScriptOpcode300Handle(u16 opcode) {
    SVECTOR step;
    RECT window;
    VECTOR position;
    WorldActor* actor;
    s32 value;
    s32 first;
    s32 second;
    s32 speed;
    s32 third;

    if (g_WorldActiveActor == NULL) {
        WmDebugError(0x43);
    }
    switch (opcode) {
    case SCRIPT_ADD_ACTOR:
        value = WmScriptPopStack();
        if (!WmSetActiveEntityWithModelId(value)) {
            WmInsertInEntityStructList();
            WmInitActiveEntityStruct(value);
            WorldActorStartScript(value, 0);
        }
        break;
    case SCRIPT_RIDE_ACTOR:
        WmScriptPushToStoreStack(g_WorldActiveActor->model);
        actor = g_WorldActiveActor;
        WmUnlinkEntityFromAll(actor);
        value = WmScriptPopStack();
        if (!WmSetActiveEntityWithModelId(value)) {
            WmInsertInEntityStructList();
            WmInitActiveEntityStruct(value);
        }
        g_WorldActiveActor->riding = actor;
        g_WorldActiveActor->flags |= ACTOR_VISIBLE;
        break;
    case SCRIPT_SELECT_PLAYER:
        WmSetActiveEntityAsPcEntity();
        WorldSetPlayerDirection(g_WorldPlayer->direction);
        break;
    case SCRIPT_SELECT_ACTOR:
        WmSetActiveEntityWithModelId(WmScriptPopStack());
        break;
    case SCRIPT_SET_MODEL:
        g_WorldActiveActor->model = WmScriptPopStack();
        break;
    case SCRIPT_SET_CONTROL:
        WmFadeOut(WmScriptPopStack(), 3);
        break;
    case SCRIPT_SET_FAST_SPEED:
        g_WorldActiveActor->walkSpeed = WmScriptPopStack();
        g_WorldActiveActor->flags |= ACTOR_FAST;
        break;
    case SCRIPT_SET_SPEED:
        g_WorldActiveActor->walkSpeed = WmScriptPopStack();
        g_WorldActiveActor->flags &= ~ACTOR_FAST;
        break;
    case SCRIPT_SET_DIRECTION:
        g_WorldActiveActor->facing = g_WorldActiveActor->direction = (WmScriptPopStack() << 4) & 0xFFF;
        if (g_WorldActiveActor == g_WorldPlayer) {
            WorldSetPlayerDirection(g_WorldActiveActor->direction);
        }
        break;
    case SCRIPT_SET_FACING:
        g_WorldActiveActor->facing = (WmScriptPopStack() << 4) & 0xFFF;
        break;
    case SCRIPT_FACE_ACTOR:
        actor = g_WorldActiveActor;
        value = WmScriptPopStack() << 4;
        if (g_WorldActiveActor != NULL && WmSetActiveEntityWithModelId(WmScriptPopStack())) {
            actor->direction = WmGetRotFromEntityToEntity(&actor->pos, &g_WorldActiveActor->pos) + value;
        }
        g_WorldActiveActor = actor;
        break;
    case SCRIPT_STORE_POINT:
        value = WmScriptPopStack();
        if (value >= 0 && value < NUM_POINTS) {
            g_WorldScriptPoints[value] = g_WorldActiveActor->pos;
            g_WorldScriptPoints[value].vy = 0;
        }
        break;
    case SCRIPT_FACE_POINT:
        value = WmScriptPopStack();
        if (value >= 0 && value < NUM_POINTS) {
            g_WorldActiveActor->facing = g_WorldActiveActor->direction =
                WmGetRotFromEntityToEntity(&g_WorldActiveActor->pos, &g_WorldScriptPoints[value]);
        }
        break;
    case SCRIPT_SET_CHUNK:
        second = WmScriptPopStack();
        first = WmScriptPopStack();
        g_WorldActiveActor->pos.vx &= CHUNK_MASK;
        g_WorldActiveActor->pos.vx |= (first << CHUNK_SHIFT);
        g_WorldActiveActor->pos.vz &= CHUNK_MASK;
        g_WorldActiveActor->pos.vz |= (second << CHUNK_SHIFT);
        if (g_WorldActiveActor->pos.vx != g_WorldActiveActor->previous.vx ||
            g_WorldActiveActor->pos.vz != g_WorldActiveActor->previous.vz) {
            g_WorldActiveActor->flags |= ACTOR_MOVED;
        }
        break;
    case SCRIPT_SET_POSITION:
        second = WmScriptPopStack();
        first = WmScriptPopStack();
        g_WorldActiveActor->pos.vx &= ~CHUNK_MASK;
        g_WorldActiveActor->pos.vx |= (first & CHUNK_MASK);
        g_WorldActiveActor->pos.vz &= ~CHUNK_MASK;
        g_WorldActiveActor->pos.vz |= (second & CHUNK_MASK);
        if (g_WorldActiveActor->pos.vx != g_WorldActiveActor->previous.vx ||
            g_WorldActiveActor->pos.vz != g_WorldActiveActor->previous.vz) {
            g_WorldActiveActor->flags |= ACTOR_MOVED;
        }
        break;
    case SCRIPT_MOVE_TO_ACTOR:
        actor = g_WorldActiveActor;
        if (actor != NULL && WmSetActiveEntityWithModelId(WmScriptPopStack())) {
            actor->pos = g_WorldActiveActor->pos;
            actor->previous = g_WorldActiveActor->previous;
            actor->flags |= ACTOR_MOVED;
        }
        g_WorldActiveActor = actor;
        break;
    case SCRIPT_SET_ANIMATION:
        if (WmScriptPopStack()) {
            g_WorldActiveActor->flags &= ~ACTOR_HOLDS_FRAME;
        } else {
            g_WorldActiveActor->flags |= ACTOR_HOLDS_FRAME;
        }
        g_WorldActiveActor->animation = WmScriptPopStack();
        g_WorldActiveActor->frame = 0;
        break;
    case SCRIPT_RESTORE_POSITION:
        WmSetPcEntityPosAndAltPos(&g_WorldSavedPosition);
        break;
    case SCRIPT_SET_SINK_SPEED:
        g_WorldActiveActor->sinkSpeed = WmScriptPopStack();
        break;
    case SCRIPT_SET_OFFSET:
        g_WorldActiveActor->offsetY = WmScriptPopStack();
        break;
    case SCRIPT_SET_FALL_SPEED:
        g_WorldActiveActor->fallSpeed = WmScriptPopStack();
        g_WorldActiveActor->flags |= ACTOR_DISABLED;
        break;
    case SCRIPT_SET_HEIGHT:
        g_WorldActiveActor->pos.vy = WmScriptPopStack();
        g_WorldActiveActor->flags |= ACTOR_DISABLED;
        break;
    case SCRIPT_STEP_BACK:
        WorldActorStepBack();
        break;
    case SCRIPT_ENTER_ACTOR:
        if (WmIsActiveEntitySeparateFromPcEntity()) {
            WorldPlayerEnter(1);
        }
        break;
    case SCRIPT_REMOVE_ACTOR:
        WmUnlinkActiveEntityFromAll();
        break;
    case SCRIPT_SHOW_ACTOR:
        g_WorldActiveActor->flags &= ~ACTOR_HIDDEN;
        break;
    case SCRIPT_HIDE_ACTOR:
        g_WorldActiveActor->flags |= ACTOR_HIDDEN;
        break;
    case SCRIPT_FADE_IN:
        second = WmScriptPopStack();
        WmSetFadeIn(WmScriptPopStack(), second);
        break;
    case SCRIPT_FADE_OUT:
        second = WmScriptPopStack();
        WmSetFadeOut(WmScriptPopStack(), second);
        break;
    case SCRIPT_SELECT_LIGHT:
        second = WmScriptPopStack();
        WorldLightSelect(WmScriptPopStack(), second);
        break;
    case SCRIPT_SET_LIGHT_CHUNK:
        second = WmScriptPopStack();
        WmSetActivePointMeshCoords(WmScriptPopStack(), second);
        break;
    case SCRIPT_SET_LIGHT_POSITION:
        second = WmScriptPopStack();
        WmSetActivePointCoordsInMesh(WmScriptPopStack(), second);
        break;
    case SCRIPT_SET_LIGHT_COLOR:
        third = WmScriptPopStack();
        second = WmScriptPopStack();
        WmSetActivePointColour(WmScriptPopStack(), second, third);
        break;
    case SCRIPT_SET_LIGHT_RANGE:
        WorldLightSetFar(WmScriptPopStack());
        WorldLightSetNear(WmScriptPopStack());
        break;
    case SCRIPT_SET_SKY_TOP:
        third = WmScriptPopStack();
        second = WmScriptPopStack();
        WmSetActivePointSkyColour(WmScriptPopStack(), second, third);
        break;
    case SCRIPT_SET_SKY_BOTTOM:
        third = WmScriptPopStack();
        second = WmScriptPopStack();
        WorldLightSetSkyBottom(WmScriptPopStack(), second, third);
        break;
    case SCRIPT_SET_CAMERA_MODE:
        WorldSetCameraMode(WmScriptPopStack());
        break;
    case SCRIPT_TURN_CAMERA:
        WmSetDesiredCamRot(WmScriptPopStack() << 4);
        break;
    case SCRIPT_SET_CAMERA_ANGLE:
        WmSetCamRot(WmScriptPopStack() << 4);
        break;
    case SCRIPT_SET_CAMERA_TURN_SPEED:
        WorldSetCameraTurnSpeed(WmScriptPopStack());
        break;
    case SCRIPT_SET_CAMERA_ZOOM_SPEED:
        WorldSetCameraZoomSpeed(WmScriptPopStack());
        break;
    case SCRIPT_SET_CAMERA_TILT_SPEED:
        WorldSetCameraTiltSpeed(WmScriptPopStack());
        break;
    case SCRIPT_SET_SHAKING:
        WmSetShaking(WmScriptPopStack());
        break;
    case SCRIPT_PLAY_SOUND:
        WorldPlaySound(WmScriptPopStack());
        break;
    case SCRIPT_START_ZOLOM:
        WorldZolomStart();
        break;
    case SCRIPT_START_BATTLE:
        WorldSetMusicForced(1);
        PlayMusicTrack(4);
        WorldStartBattle(WmScriptPopStack());
        break;
#ifndef RETAIL_JP // the first release has no countdown
    case SCRIPT_START_COUNTDOWN:
        WorldStartCountdown(WmScriptPopStack());
        break;
#endif
    case SCRIPT_SET_ENCOUNTERS:
        WorldSetEncounters(WmScriptPopStack());
        break;
    case SCRIPT_ENTER_FIELD:
        second = WmScriptPopStack();
        WorldEnterField((WmScriptPopStack() << 8) | second);
        break;
    case SCRIPT_REQUEST_FIELD:
        WmRequestFieldLoad(WmScriptPopStack());
        break;
    case SCRIPT_SET_MAP_VIEW:
        WmSetCamViewAndMode(WmScriptPopStack());
        break;
    case SCRIPT_SET_WAIT:
        g_WorldScriptActor->waitFrames = WmScriptPopStack();
        break;
    case SCRIPT_ENTER_VEHICLE:
        WorldPlayerEnterVehicle();
        break;
    case SCRIPT_LEAVE_UNDERWATER:
        WmSubmarineFloatToPlanet();
        break;
    case SCRIPT_LEAVE_VEHICLE:
        WorldPlayerLeaveVehicle();
        break;
    case SCRIPT_SET_ENTERABLE:
        if (WmScriptPopStack()) {
            g_WorldActiveActor->flags &= ~ACTOR_IGNORED;
        } else {
            g_WorldActiveActor->flags |= ACTOR_IGNORED;
        }
        break;
    case SCRIPT_START_BRIDGE:
        g_WorldActiveActor->flags |= ACTOR_IGNORED;
        WorldBridgeSetState(3);
        break;
    case SCRIPT_SET_CONTROL_MODE:
        WorldSetControlMode(WmScriptPopStack());
        break;
    case SCRIPT_SET_CHOCOBO_KIND:
        value = WmScriptPopStack();
        WorldSetChocoboKind(value);
        WmApplyModelLightingById(0x13, value);
        break;
    case SCRIPT_SET_SUBMARINE_COLOR:
        WmApplyModelLightingById(0xD, WmScriptPopStack() + 5);
        break;
    case SCRIPT_FACE_LIGHT:
        if (g_WorldActiveActor != NULL) {
            WorldLightSelect(WmScriptPopStack(), -1);
            WmGetPosFromActiveEntity(&position);
            g_WorldActiveActor->facing = g_WorldActiveActor->direction = g_WorldActiveActor->angle =
                WorldGetDirectionToLight(&position);
            g_WorldActiveActor->turn = 0;
        }
        break;
    case SCRIPT_SET_PROGRESS:
        WmSetWorldProgress(WmScriptPopStack());
        break;
    case SCRIPT_START_EFFECT:
        WorldEffectStart(g_WorldActiveActor, WmScriptPopStack());
        break;
    case SCRIPT_START_SMOKE:
        third = WmScriptPopStack();
        second = WmScriptPopStack();
        value = WmScriptPopStack();
        if (g_WorldActiveActor != NULL) {
            WorldSmokeStart(value, g_WorldActiveActor->model, second, third);
        }
        break;
    case SCRIPT_STOP_SMOKE:
        WorldSmokeStop(WmScriptPopStack());
        break;
    case SCRIPT_SET_METEOR:
        WorldSetMeteorVisible(WmScriptPopStack());
        break;
    case SCRIPT_PLAY_MUSIC:
        WorldSetMusicForced(1);
        value = WmScriptPopStack();
        PlayMusicTrack(value);
        if (value) {
            WorldSetMusicForced(0);
        }
        break;
    case SCRIPT_SET_MUSIC_VOLUME:
        WmSetMusicVolume(WmScriptPopStack());
        break;
    case SCRIPT_SET_WINDOW:
        window.h = WmScriptPopStack();
        window.w = WmScriptPopStack();
        window.y = WmScriptPopStack();
        window.x = WmScriptPopStack();
        WmDialogSetPosAndSizeForId0(&window);
        break;
    case SCRIPT_SET_WINDOW_MODE:
        second = WmScriptPopStack();
        WmDialogSetModeAndPermanencyForId0(WmScriptPopStack(), second);
        break;
    case SCRIPT_SHOW_MESSAGE:
        WmDialogSetMessageToShowForId0(WmScriptPopStack());
        break;
    case SCRIPT_SHOW_QUESTION:
        third = WmScriptPopStack();
        second = WmScriptPopStack();
        WmDialogSetAskToShowForId0(WmScriptPopStack(), second, third);
        break;
    case SCRIPT_WAIT_ANSWER:
        if (WmDialogGetAskResult() < 0 && !g_WorldScriptSkipsWaits) {
            g_WorldActiveActor->script--;
            return 1;
        }
        break;
    case SCRIPT_WAIT_WINDOW_READY:
        if (!g_WorldScriptSkipsWaits) {
            value = WmDialogSetWindowWithId0ToClose();
            g_WorldActiveActor->script -= value;
            return value;
        }
        break;
    case SCRIPT_WAIT_WINDOW_CLOSED:
        if (!g_WorldScriptSkipsWaits) {
            value = WmDialogIsWindowWithId0Showing();
            g_WorldActiveActor->script -= value;
            return value;
        }
        break;
    case SCRIPT_WAIT_CALLED:
        if (!g_WorldScriptSkipsWaits) {
            actor = g_WorldActiveActor;
            WmSetActiveEntityWithModelId(g_WorldScriptActor->calledModel);
            value = g_WorldActiveActor->priority != 0;
            g_WorldActiveActor = actor;
            actor->script -= value;
            return value;
        }
        break;
    case SCRIPT_RELOAD_CHUNKS:
        WorldReloadChunks();
        break;
    case SCRIPT_WAIT_TRACK:
        if (!g_WorldScriptSkipsWaits) {
            value = WorldTrackGetState() == 0;
            g_WorldScriptActor->script -= value;
            return value;
        }
        break;
    case SCRIPT_START_TRACK:
        WorldTrackStart(WmScriptPopStack());
        break;
    case SCRIPT_WAIT_TRACK_MOVES:
        if (!g_WorldScriptSkipsWaits) {
            value = WorldTrackIsMoving();
            g_WorldScriptActor->script -= value;
            return value;
        }
        break;
    case SCRIPT_WAIT_MOVING:
        if (g_WorldScriptMoved) {
            g_WorldScriptActor->script--;
            return 1;
        }
        if (--g_WorldScriptActor->waitFrames) {
            g_WorldScriptActor->script--;
        } else {
            g_WorldScriptMoved = 1;
        }
        step.vx = step.vy = 0;
        speed = g_WorldActiveActor->walkSpeed;
        if (g_WorldActiveActor->flags & ACTOR_FAST) {
            speed <<= 4;
        }
        step.vz = speed;
        WmRotateVectorByYAngle(&step, g_WorldActiveActor->facing);
        WmMoveActiveEntity(step.vx, step.vz);
        g_WorldActiveActor->offsetY -= g_WorldActiveActor->sinkSpeed;
        g_WorldActiveActor->pos.vy += g_WorldActiveActor->fallSpeed;
        return g_WorldScriptActor->waitFrames != 0;
    }
    return 0;
}
