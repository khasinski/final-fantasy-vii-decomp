#ifndef WORLD_ZOLOM_H
#define WORLD_ZOLOM_H

#include "world_chunk.h"

#define NUM_SEGMENTS 12

#define TRAIL_SIZE 48

typedef struct {
    u16 x;
    u16 z;
    s16 angle;
    s16 height;
} WorldZolomPoint;

extern WorldZolomPoint g_WorldZolomTrail[TRAIL_SIZE];
extern WorldZolomPoint* g_WorldZolomHead;
extern s16 g_WorldZolomAngle;
extern POLY_FT4 g_WorldZolomPrims[2][NUM_SEGMENTS];
extern s16 g_WorldZolomTurnFrames;
extern s16 g_WorldZolomTurn;
extern s32 g_WorldZolomHit; // the head is over the marsh
extern s32 g_WorldZolomActive;
extern s32 g_WorldZolomSide; // of the marsh, on which the player came in: 1 for the larger x
extern WorldStoredTriangle g_WorldZolomTriangles[NUM_STORED_TRIANGLES];
extern s32 g_WorldPlayerTerrain; // of the last frame
extern s32 g_WorldPlayerModel;

void WorldZolomInit(void);
void WorldZolomStart(void);
s32 WorldZolomGetSide(void);
void UpdateZolomGroundHeight(WorldChunk* chunk);
void WorldUpdateZolom(void);

#endif
