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

enum { MODEL_HIGHWIND = 3, MODEL_TINY_BRONCO = 5, MODEL_BUGGY = 6, MODEL_ULTIMATE_WEAPON = 11 };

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
} WorldBuffer;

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
s32 WorldGetControlMode(void);
s32 WorldIsPlayerOnChocobo(void);

#endif
