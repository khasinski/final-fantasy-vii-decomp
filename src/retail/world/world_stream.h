#ifndef WORLD_STREAM_H
#define WORLD_STREAM_H

#include "world_chunk.h"

#define CHUNK_BYTES 0x1200
#define NUM_BLOCK_REQUESTS 20
#define NUM_CHUNKS 32
#define NUM_CHUNK_REQUESTS 64

typedef struct WorldChunkRequest {
    struct WorldChunkRequest* next;
    WorldChunk* chunk;
} WorldChunkRequest;

extern WorldBlock g_WorldBlocks[];
extern u8* g_WorldBlockData; // a place of BLOCK_BYTES for each of g_WorldBlocks
extern WorldBlock* g_WorldFreeBlocks;
extern s32 g_WorldBlockTimer;   // full while a block is read, then runs down until the next one
extern s32 g_WorldChunksFilled; // 0 until WorldChunksFill has run for the first time
extern WorldBlock* g_WorldFreeBlockRequests;
extern WorldBlock* g_WorldLoadedBlocks;
extern s32 g_WorldLoadingBlock; // place of the block being read, -1 when there is none
extern WorldBlock* g_WorldWaitingBlockRequests;
extern WorldBlock* g_WorldWaitingBlocks;
extern s32 g_WorldWaitingFrames;

extern WorldBlock g_WorldBlockRequests[NUM_BLOCK_REQUESTS];
extern s32 g_WorldFileBlock;
extern WorldChunkRequest g_WorldChunkRequests[NUM_CHUNK_REQUESTS];
extern WorldChunkRequest* g_WorldFreeChunkRequests;
extern WorldChunkRequest* g_WorldWaitingChunkRequests;
extern u8 g_WorldChunkData[NUM_CHUNKS][CHUNK_BYTES];
extern WorldChunk g_WorldChunkPool[NUM_CHUNKS];

extern u8 g_WorldMapColumns[]; // in blocks, for each map
extern u8 g_WorldMapRows[];

extern VECTOR g_WorldCameraTarget;
extern s32 g_WorldCameraMoving;

// world_block_load.c
void WorldInitLoadMapFileStruct(void);
void WorldQueueBlocksAroundPos(VECTOR* position);
WorldBlock* WorldAssignRegionToNode(WorldBlock* request);
void WorldLoadClosestMapFileBlock(s16 chunkX, s16 chunkZ);
void UpdateRegionLoad(void);
s16 WorldGetNumberOfMapToLoad(void);
void InitChunkNodePool(void);
WorldBlock* WorldGetElementWithBlockIdAndSetItFirst(s16 id);
s32 IsRegionLoading(s16 id);
void WorldRequestChunk(WorldChunk* chunk);
void WorldLzsDecompress(u32* source, u8* target);
void WorldChunksFill(void);
s32 ExpireChunks(void);
void InitChunkPool(void);

// world_blocks.c
void WorldLoadFirstBlocks(void);

// world_chunks.c
void WorldFindVisibleChunks(VECTOR* position, s32 angle, s32 (*visible)[5]);
s32 WorldGetChunkOffset(WorldChunk* chunk, s16 x, s16 z, s16* dx, s16* dz);
void WorldRequestVisibleChunks(VECTOR* position, s16 angle);
void WorldExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ);
void WorldLoopCoordsAroundWorld(VECTOR* position);
void WorldCameraFollow(VECTOR* position, s32 mode);
void WorldGetCameraTarget(VECTOR* position);

#endif
