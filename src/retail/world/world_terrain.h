#ifndef WORLD_TERRAIN_H
#define WORLD_TERRAIN_H

#include "world_private.h"

#define NUM_BRIDGES 3

extern s32 g_WorldChocoboTerrains[5]; // for each kind
extern s16 g_WorldViewPitch;

extern s32 g_WorldBridgeTime;
extern s32 g_WorldBridgePushX; // moves the player along with the bridge
extern s32 g_WorldBridgePushZ;
extern WorldBridge g_WorldBridges[NUM_BRIDGES];
extern s16 g_WorldSnowFlag; // the next to leave
extern s16 g_WorldSnowTurn; // of the camera in each frame of a gust
extern s16 g_WorldSnowTimer;
extern s16 g_WorldSnowGustTime; // at the end of the timer
extern s16 g_WorldSnowPeriod;   // only written
extern s16 g_WorldSnowDirection;

// world_terrain_draw.s
void WorldTransformVertices(SVECTOR* vertices, s32 distance);
void WorldProjectVertices(void);
void WorldDrawTriangles(WorldTriangle* triangles, WorldTriangle* end, SVECTOR* normals, u_long* prims);
s32 WorldTriangleContains(WorldTriangle* triangle, SVECTOR* position, s32* height);

// world_terrain.c
s32 WorldGetCameraView(void);
s32 WorldGetRealCamRot(void);
void WorldSetDesiredCamRot(s32 angle);
void WorldSetCamRot(s32 angle);
void WorldSetControlMode(s32 mode);
s32 WorldGetControlMode(void);
s32 WorldGetCameraRoll(void);
void WorldSetCameraRoll(s32 roll);
s32 WorldGetMapId(void);
void WorldCalcViewMatrix(s16 angle);
void WorldSetTranslationVectorInViewSpace(SVECTOR* point);
void WorldApplyViewMatrix(void);
s16 WorldGetViewPitch(void);
void WorldSetCamView(s32 view);

// world_bridge.c
void WorldSnowReset(s16 flag);
s32 WorldSnowUpdate(s32 isMoving, s32 leavesFlags);
s16 WorldSnowGetNextFlag(void);
void WorldBridgesRestore(u32 state);
s32 WorldBridgesSave(void);
void WorldBridgeSwing(s16 chunkX, s16 chunkZ);
void WorldBridgePush(s32* x, s32* z);
void WorldBridgesUpdate(void);

#endif
