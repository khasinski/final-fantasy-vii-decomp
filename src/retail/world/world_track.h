#ifndef WORLD_TRACK_H
#define WORLD_TRACK_H

#include "world_chunk.h"

typedef struct {
    WorldChunk* chunk;
    WorldTriangle* triangle;
    u8 tried;      // edges, a bit for each
} WorldTrackPoint; // size: 0xC

extern s32 g_WorldTrackRestart;

extern WorldTrackPoint g_WorldTrack[];
extern WorldTrackPoint* g_WorldTrackCurrent;
extern WorldChunk* g_WorldTrackChunks[20]; // where the track has been
extern WorldChunk** g_WorldTrackChunksEnd;
extern s32 g_WorldTrackRequested;
extern WorldTrackPoint* g_WorldTrackEnd;
extern s32 g_WorldTrackState;
extern s32 g_WorldTrackAroundCrater;
extern WorldTrackPoint* g_WorldTrackPositions[3];
extern s32 g_WorldTrackMoves[3];
extern VECTOR g_WorldTrackTargets[3];
extern s32 g_WorldTrackDirections[3];
extern s32 g_WorldTrackDistances[3];
extern s32 g_WorldTrackEvent;
extern s32 g_WorldTrackBorder; // the track waits for a chunk behind this border
extern s16 g_WorldTrackNextX;
extern s16 g_WorldTrackNextZ;
extern SVECTOR g_WorldTrackNextPosition;
extern WorldTriangle* g_WorldTrackLastTriangle; // cleared when it is drawn

void WorldTrackInit(void);
void WorldTrackEnterChunk(WorldChunk* chunk);
void WorldTrackFind(WorldChunk* chunk, WorldTriangle* triangle);
void WorldTrackStart(s32 event);
void WorldTrackRun(void);
void WorldTrackSetEvent(s32 event);
s32 WorldTrackGetState(void);
s32 WorldTrackIsMoving(void);

#endif
