// Names shared by the retail sources of the world map.
#ifndef WORLD_PRIVATE_H
#define WORLD_PRIVATE_H

#include <game.h>
#include <libgpu.h>
#include <libgte.h>

#define WORLD_CHARACTER_FILE ((u_long*)0x8014A600) // the model of the leader is unpacked here

enum { WORLD_MAP_OVERWORLD, WORLD_MAP_OVERWORLD_LATE, WORLD_MAP_UNDERWATER, WORLD_MAP_SNOW };
enum { WORLD_STATE_RUNNING = 1 };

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
s32 WmGetCameraView(void);
s32 WmGetModelIdFromPcEntity(void);
void WmSetPcEntityAsActiveEntity(void);
s32 WmSetActiveEntityWithModelId(s32 model);
void WmGetPosFromActiveEntity(VECTOR* position);
void WmGetPosFromPcEntity(VECTOR* position);

#endif
