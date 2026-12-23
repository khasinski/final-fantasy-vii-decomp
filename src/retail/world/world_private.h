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

enum { ACTOR_MOVED = 1, ACTOR_DISABLED = 0x80 };

typedef struct WorldActor {
    /* 0x00 */ struct WorldActor* next;
    /* 0x04 */ struct WorldActor* collide;
    /* 0x08 */ struct WorldActor* riding;
    /* 0x0C */ VECTOR pos;
    /* 0x1C */ VECTOR previous; // vy is the height of the ground
    /* 0x2C */ s32 scripts[3];
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s16 unk3C;
    /* 0x3E */ u16 unk3E;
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
    /* 0x52 */ u8 unk52[14];
    /* 0x60 */ WorldStoredTriangle triangles[6];
    /* 0x90 */ POLY_FT4 shadow[2];
} WorldActor; // size: 0xE0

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

#endif
