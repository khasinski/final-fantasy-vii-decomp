// The ground of the world map
#ifndef WORLD_CHUNK_H
#define WORLD_CHUNK_H

#include "world_private.h"

typedef struct WorldTriangle {
    u8 vertices[3];
    u8 ground; // terrain in the low 5 bits, script above
    u8 uvs[6];
    u8 texture;
    u8 flags;
} WorldTriangle; // size: 0xC

typedef struct WorldChunk {
    /* 0x00 */ struct WorldChunk* next;
    /* 0x04 */ WorldTriangle* triangles;
    /* 0x08 */ SVECTOR* vertices;
    /* 0x0C */ SVECTOR* normals;
    /* 0x10 */ s16 x;
    /* 0x12 */ s16 z;
    /* 0x14 */ s16 numTriangles;
    /* 0x16 */ s16 age; // frames spent waiting for its block to load
} WorldChunk; // size: 0x18

#define NUM_STORED_TRIANGLES 6
#define CHUNK_POSITION(chunk) (*(s32*)&(chunk)->x) // x and z in one word, also of a WorldStoredTriangle

s32 WmIsTerrainPassableByModel(s32 ground, u8 model);
s32 WorldFindTriangle(WorldChunk* chunk, SVECTOR* position, WorldStoredTriangle* last, s16* height,
                      WorldTriangle** triangle, s16* ground, u8 model);

extern WorldChunk* g_WorldChunks;
extern WorldChunk* g_WorldFreeChunks;
extern WorldChunk* g_WorldPlayerChunk;
extern WorldTriangle* g_WorldPlayerTriangle;
extern WorldChunk* g_WorldWaitingChunks;

#endif
