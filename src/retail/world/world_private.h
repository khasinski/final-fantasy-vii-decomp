// Names shared by the retail sources of the world map.
#ifndef WORLD_PRIVATE_H
#define WORLD_PRIVATE_H

#include <game.h>
#include <libgpu.h>
#include <libgte.h>

#define WORLD_CHARACTER_FILE ((u_long*)0x8014A600) // the model of the leader is unpacked here

typedef struct {
    struct WorldTriangle* tri;
    s16 x;
    s16 z;
} WorldStoredTriangle; // size: 0x8

enum {
    ACTOR_MOVED = 1,
    ACTOR_VISIBLE = 2,
    ACTOR_HIDDEN = 8,
    ACTOR_IGNORED = 0x10,
    ACTOR_HOLDS_FRAME = 0x20,
    ACTOR_FAST = 0x40,
    ACTOR_DISABLED = 0x80
};

enum { MODEL_HIGHWIND = 3, MODEL_TINY_BRONCO = 5, MODEL_BUGGY = 6, MODEL_ULTIMATE_WEAPON = 11, MODEL_SUBMARINE = 13 };
enum { WORLD_EXIT_FIELD, WORLD_EXIT_BATTLE, WORLD_EXIT_MENU }; // what comes before or after the map
// what the player does when getting on or off
enum { ENTER_NONE, ENTER_FADES, ENTER_LEAVES };

typedef struct WorldActor {
    /* 0x00 */ struct WorldActor* next;
    /* 0x04 */ struct WorldActor* collide;
    /* 0x08 */ struct WorldActor* riding;
    /* 0x0C */ VECTOR pos;
    /* 0x1C */ VECTOR previous; // vy is the height of the ground
    /* 0x2C */ s32 scripts[3];
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s16 angle;
    /* 0x3E */ u16 turn; // added to the angle, follows the direction smoothly
    /* 0x40 */ s16 direction;
    /* 0x42 */ s16 unk42;
    /* 0x44 */ s16 offsetY;
    /* 0x46 */ s16 script;
    /* 0x48 */ s16 unk48;
    /* 0x4A */ s16 walkmesh;
    /* 0x4C */ s16 facing;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ u8 model;
    /* 0x51 */ u8 flags;
    /* 0x52 */ u8 calledModel; // its script was started by this one
    /* 0x53 */ u8 frame;
    /* 0x54 */ u8 callDepth;
    /* 0x55 */ u8 walkSpeed;
    /* 0x56 */ u8 waitFrames;
    /* 0x57 */ u8 priority;  // of the running script, 0 when there is none
    /* 0x58 */ u8 speed;     // of the animation, 16 for a frame in each step
    /* 0x59 */ u8 frameTime; // what is left of the last step
    /* 0x5A */ u8 unk5A[2];
    /* 0x5C */ s8 sinkSpeed;
    /* 0x5D */ s8 animation; // 0 follows the movement
    /* 0x5E */ s8 kawaiType;
    /* 0x5F */ s8 fallSpeed;
    /* 0x60 */ WorldStoredTriangle triangles[6];
    /* 0x90 */ POLY_FT4 shadow[2];
} WorldActor; // size: 0xE0

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))
#define FULL_TURN 0x1000
#define HALF_TURN 0x800

#define NUM_WORLD_POINTS 3 // positions which the scripts store

#define CHUNK_SHIFT 13
#define CHUNK_SIZE (1 << CHUNK_SHIFT)
#define WORLD_WIDTH (36 * CHUNK_SIZE)
#define WORLD_HEIGHT (28 * CHUNK_SIZE)

extern WorldActor* g_WorldPlayer;

enum { WORLD_MAP_OVERWORLD, WORLD_MAP_OVERWORLD_LATE, WORLD_MAP_UNDERWATER, WORLD_MAP_SNOW };
enum { WORLD_STATE_RUNNING = 1 };

#define WORLD_OT_FAR 2500

typedef struct {
    /* 0x0000 */ DRAWENV draw;
    /* 0x005C */ DISPENV display;
    /* 0x0070 */ OT_TYPE ot[0x1000];
    /* 0x4070 */ POLY_GT3* triangles;
} WorldBuffer; // size: 0x4074

extern WorldBuffer* g_WorldBuffer;
extern OT_TYPE* g_WorldOt; // the nearest entry of this frame
extern s32 g_WorldState;
extern s32 g_WorldBoarding;
extern s32 g_WorldFrameSteps;
extern s32 g_WorldMapId;
extern s32 g_WorldUiMode;
extern s32 g_WorldUiModeSaved;
extern s32 g_WorldUiScale; // 8 for the small map, 24 for the large one

s32 WmAddMutexPriority(s16 priority);
s32 WmRandom(void);
s32 WmIsPcEntityMoving(void);
s32 WmGetCurrRenderBufferId(void);
s32 WmGetWmId(void);
s32 WmGetPcEntityTerrainId(void);
s32 WmGetCameraView(void);
s32 WmGetModelIdFromPcEntity(void);
void WmSetPcEntityAsActiveEntity(void);
s32 WmSetActiveEntityWithModelId(s32 model);
void WmGetPosFromActiveEntity(VECTOR* position);
void WmGetPosFromPcEntity(VECTOR* position);
void WmDebugError(s32 code);
void WmExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ);
void WmFadeOut(s32 type, s32 speed);
s32 WmGetModelIdFromActiveEntity(void);
s16 WmGetRotFromVector(s32 x, s32 z);
s32 WmIsModelIdInMask(s32 mask, s32 model);
s32 WmIsPcEntityModelInMask(s32 mask);
s32 WmIsPcEntityPosNeedRecalculation(void);
void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle);
void WmSetFadeOut(s32 speed, s32 kind);
void WmSubmarineFloatToPlanet(void);
s32 WorldGetCameraDistance(void);
s32 WorldGetCameraRoll(void);
void WorldGetCameraTarget(VECTOR* position);
s32 WorldGetEnterState(void);
s32 WorldIsPlayerOnChocobo(void);

#define NUM_BRIDGE_VERTICES 12

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 z;
    /* 0x4 */ s16 angle;
    /* 0x6 */ s16 swing;
    /* 0x8 */ s8 vertices[NUM_BRIDGE_VERTICES]; // -1 ends the list
} WorldBridge;                                  // size: 0x14

typedef struct {
    s16 x;
    s16 y;
    u16 triangle;
    u16 field;
    u8 directions[4]; // always the same
} WorldEntrance;      // size: 0xC

#define NUM_WORLD_LIGHTS 16

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ CVECTOR color; // cd: is it on?
    /* 0x14 */ CVECTOR skyTop;
    /* 0x18 */ CVECTOR skyBottom;
    /* 0x1C */ s32 range;  // where the light fades out, in units of 1024
    /* 0x20 */ s32 radius; // where it starts to fade
} WorldLight;              // size: 0x24

extern WorldLight g_WorldLights[NUM_WORLD_LIGHTS];

typedef struct {
    s32 sector;
    s32 size;
} WorldFile;

extern WorldEntrance g_WorldEntrances[]; // two for each field that has an entrance on the map
extern WorldFile g_WorldDataFiles[];
extern WorldFile g_WorldRestFiles[];   // what is missing in the preloaded module
extern WorldFile g_WorldMapQuarters[]; // groups of four blocks, one for each position
extern s32 g_WorldCharacterFiles[];    // pairs of sector and size
extern WorldFile g_WorldMapFiles[];
extern WorldFile g_WorldScriptFiles[];
extern WorldFile g_WorldFieldTableFile;

// For a player who has to leave the place where a battle or a menu began
enum { STEP_NONE, STEP_FORWARD, STEP_REQUESTED };
enum { VIEW_HIGH, VIEW_FAR, VIEW_BEHIND, VIEW_AIRSHIP };

typedef struct WorldBlock {
    struct WorldBlock* next;
    s16 id;
    s16 index;
} WorldBlock;

extern WorldBlock g_WorldBlocks[];
extern WorldBlock* g_WorldFreeBlocks;
extern VECTOR g_WorldScriptPoints[NUM_WORLD_POINTS];
extern WorldActor* g_WorldActiveActor;
extern s32 g_WorldCameraAngle;
extern s32 g_WorldCameraTransition;
extern s32 g_WorldCameraRoll;
extern s32 g_WorldCameraRotation;
extern s32 g_WorldCameraTargetAngle;
extern s32 g_WorldCameraTilt;
extern s32 g_WorldCameraView;
extern s32 g_WorldCanRise;
extern s32 g_WorldControlMode;
extern s32 g_WorldFlightCeiling;
extern s32 g_WorldGroundHeight;
extern s32 g_WorldInputDelay;
extern s32 g_WorldInputOn;
extern s32 g_WorldPlayerDirection;
extern s32 g_WorldPreloadedModule;
extern s32 g_WorldScreenShift;
extern s32 g_WorldScreenTargetShift;
extern s32 g_WorldSkyVisible;
extern s32 g_WorldTiltInput;

WorldActor* WmInsertInEntityStructList(void);
s32 WmGetDistanceBetweenPoints(VECTOR* a, VECTOR* b);
s32 WmGetPcCharModelIdFromParty(void);
s32 WmScriptPopStack(void);
s32 WorldPlayerIsReady(void);
void PlayMusicTrack(s32 track);
void ToggleAmbientSound(s32 sound);
void WmInitActiveEntityStruct(s32 model);
void WmSetActiveEntityAsPcEntity(void);
void WmSetActiveEntityDirectionAndRot(s16 direction);
void WmSetActiveEntityPos(VECTOR* position);
void WmSetCamRot(s32 angle);
void WmSetCamView(s32 view);
void WmSetMusicVolume(u32 volume);
void WmSetPcEntityPosAndAltPos(VECTOR* position);
void WorldActorStartScript(s32 model, s32 script);
void WorldActorStepBack(void);
void WorldLightSelect(u32 index, s32 kind);
void WorldPlayerEnter(s32 active);
void WorldPlayerGetOff(void);
void WorldPlayerSetHidden(s32 hidden);
void WorldTrackRequestRestart(void);
void WorldStartEvent(s32 event);

FieldModel* WmGetModelDataByModelId(s16 model);
s16 WorldGetDirectionToLight(VECTOR* position);
void WmSetCamMode(s16 mode);
void WorldSetEncounters(s32 on);
void WorldSetMusicForced(s32 on);

s16 WmGetCamMode(void);
s32 WorldBridgeIsBlocked(void);
s32 WorldModelIsChocobo(u8 model);
void WorldSetPlayerDirection(s16 direction);

void WorldPlayerBoard(void);

void WorldSetControlMode(s32 mode);

extern s32 g_WorldCameraDistance;
extern s32 g_WorldInputReason;
extern s32 g_WorldScreenDistance;
extern s32 g_WorldShaking;

void WmSetGteColourSettings(void);
void WorldCameraFollow(VECTOR* position, s32 mode);

extern s32 g_WorldBlocksLoaded;
extern s32 g_WorldPlayerReady;
extern s32 g_WorldPlayerStep;
extern s32 g_WorldPlayerStepDistance;
extern s32 g_WorldTrackRestart;

void WorldPlayerStepBack(void);

#endif
