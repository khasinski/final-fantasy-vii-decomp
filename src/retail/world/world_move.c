//! PSYQ=3.3 CC1=2.6.3
#include "world_probe.h"

#define NUM_COLUMNS 36
#define NUM_ROWS 28
#define NUM_SIDES 2
#define NUM_PROBES (NUM_DIRECTIONS * NUM_STEPS) // of one side
#define MAX_WAITING 10
#define BLOCK_LOADING_FRAMES 5
#define SAME_CHUNK(a, b) ((a)->chunkX == (b)->chunkX && (a)->chunkZ == (b)->chunkZ)

extern WorldChunk* g_WorldChunks;
extern WorldChunk* g_WorldPlayerChunk;
extern WorldTriangle* g_WorldPlayerTriangle;
extern WorldTriangle* g_WorldPlayerDrawnTriangle;
extern s32 g_WorldBridgeBlocked; // frames left
extern s32 g_WorldProbeSide;
extern s32 g_WorldProbeFrames;
extern VECTOR g_WorldPlayerPosition;
extern WorldBlock* g_WorldWaitingBlocks;
extern s32 g_WorldBlockTimer; // frames until its triangles are unpacked
extern s32 g_WorldLoadingBlock;

void WmAbortMapLoading(void);
void WmInitLoadMapFileStruct(void);
void InitChunkNodePool(void);
void InitChunkPool(void);
void WmSetMapPosAndNeighbors(WorldProbe* probe, SVECTOR* moved, SVECTOR* turn, s32 distance);
void WorldPlayerShow(void);
void WorldPlayerHide(void);
void WorldPlayerSetPosition(VECTOR* position);
void WmSetPcEntityTerrainData(s16 ground);
void BlendActorFacing(s16 direction);
void WorldTrackFind(WorldChunk* chunk, WorldTriangle* triangle);
s32 WorldGetChunkOffset(WorldChunk* chunk, s16 x, s16 z, s16* dx, s16* dz);
void WorldFindVisibleChunks(VECTOR* position, s32 angle, s32 (*visible)[5]);
void WmSetTranslationVectorInScreenSpace(SVECTOR* position);
void WorldTransformVertices(SVECTOR* vertices, s32 distance);
void WorldBridgeSwing(s16 chunkX, s16 chunkZ);
void WorldActorsUpdateInChunk(WorldChunk* chunk);
void WorldLoadLightMatrix(void);
void WorldDrawTriangles(WorldTriangle* triangles, WorldTriangle* end, SVECTOR* normals, u_long* prims);
u_long* WorldAllocPrims(s32 count);

// Moves the player to the nearest free place, then draws the ground around the camera
void WorldPlayerMove(VECTOR* start, VECTOR* camera, VECTOR* end, s16 angle) {
    WorldProbe probes[NUM_SIDES][NUM_DIRECTIONS][NUM_STEPS];
    WorldProbe* waiting[MAX_WAITING];
    SVECTOR moved;
    SVECTOR turn;
    SVECTOR origin;
    SVECTOR cameraInChunk;
    SVECTOR centerInChunk;
    VECTOR center;
    MATRIX m;
    s32 visible[5][5];
    s16 chunkX;
    s16 chunkZ;
    s16 x;
    s16 z;
    s16 dx;
    s16 dz;
    VECTOR* position;
    WorldChunk* first;
    WorldChunk* last;
    WorldChunk* chunk;
    WorldChunk* previous;
    WorldProbe* probe;
    WorldProbe* found;
    WorldProbe** next;
    WorldProbe** lastWaiting;
    WorldProbe** other;
    s32 distance;
    s32 step;
    s32 shift;

    position = NULL;
    first = NULL;
    last = NULL;
    moved.vy = 0;
    g_WorldPlayerReady = 0;
    distance = end->vx - start->vx;
    if (distance < -WORLD_WIDTH / 2) {
        distance += WORLD_WIDTH;
    } else if (distance >= WORLD_WIDTH / 2) {
        distance -= WORLD_WIDTH;
    }
    moved.vx = distance;
    distance = end->vz - start->vz;
    if (distance < -WORLD_HEIGHT / 2) {
        distance += WORLD_HEIGHT;
    } else if (distance >= WORLD_HEIGHT / 2) {
        distance -= WORLD_HEIGHT;
    }
    moved.vz = distance;
    TransMatrix(&m, start);
    turn.vx = turn.vz = 0;
    WmExtractLoopCoordsTopBottomParts(camera, &cameraInChunk, &chunkX, &chunkZ);
    WorldCameraFollow(camera, 0);
    WorldGetCameraTarget(&center);
    WmExtractLoopCoordsTopBottomParts(&center, &centerInChunk, &x, &z);
    if (x - chunkX > NUM_COLUMNS / 2) {
        x -= NUM_COLUMNS;
    } else if (x - chunkX < -NUM_COLUMNS / 2) {
        x += NUM_COLUMNS;
    }
    if (z - chunkZ > NUM_ROWS / 2) {
        z -= NUM_ROWS;
    } else if (z - chunkZ < -NUM_ROWS / 2) {
        z += NUM_ROWS;
    }
    if (x > chunkX) {
        centerInChunk.vx += CHUNK_SIZE;
    } else if (x < chunkX) {
        centerInChunk.vx -= CHUNK_SIZE;
    }
    if (z > chunkZ) {
        centerInChunk.vz += CHUNK_SIZE;
    } else if (z < chunkZ) {
        centerInChunk.vz -= CHUNK_SIZE;
    }

    turn.vy = 0;
    SetTransMatrix(&m);
    distance = 200;
    if (WmGetModelIdFromPcEntity() == MODEL_TINY_BRONCO) {
        distance = 350;
    }
    shift = 0;
    if (g_WorldPlayerStep == STEP_FORWARD || g_WorldBridgeBlocked) {
        shift = 1;
    }
    step = (0x500 << shift) >> 3;
    for (probe = probes[0][0]; probe < probes[1][0]; probe += NUM_STEPS) {
        WmSetMapPosAndNeighbors(probe, &moved, &turn, distance);
        turn.vy += step;
    }
    turn.vy = 0;
    for (probe = probes[1][0]; probe < probes[2][0]; probe += NUM_STEPS) {
        WmSetMapPosAndNeighbors(probe, &moved, &turn, distance);
        turn.vy -= step;
    }

    waiting[0] = probes[0][0];
    lastWaiting = &waiting[1];
    next = waiting;
    while (next < lastWaiting) {
        x = (*next)->chunkX;
        z = (*next)->chunkZ;
        previous = NULL;
        if (next == waiting) {
            WorldPlayerShow();
        }
        next++;
        for (chunk = g_WorldChunks; chunk != NULL; previous = chunk, chunk = chunk->next) {
            if (chunk->x == x && chunk->z == z) {
                break;
            }
        }
        if (chunk == NULL) {
            WorldPlayerHide();
            goto notLoaded; // a flag instead makes the function longer
        }
        if (previous != NULL) {
            previous->next = chunk->next;
        } else {
            g_WorldChunks = chunk->next;
        }
        chunk->next = NULL;
        if (first == NULL) {
            first = chunk;
            last = first;
        }
        if (last == NULL) {
            WmDebugError(17);
        }
        last->next = chunk;
        last = chunk;
        WorldGetChunkOffset(chunk, chunkX, chunkZ, &dx, &dz);
        origin.vx = (dx << 13) - centerInChunk.vx;
        origin.vy = -centerInChunk.vy;
        origin.vz = (dz << 13) - centerInChunk.vz;
        WmSetTranslationVectorInScreenSpace(&origin);
        WorldTransformVertices(chunk->vertices, WorldGetCameraDistance());
        ReadRotMatrix(&m);
        if (next == &waiting[1]) {
            WorldBridgeSwing(chunkX, chunkZ);
        }

        found = WorldProbeChunk(chunk, probes[g_WorldProbeSide], x, z);
        if (found != NULL) {
            for (other = next; other < lastWaiting; other++) {
                if (SAME_CHUNK(*other, found)) {
                    break;
                }
            }
            if (other >= lastWaiting) {
                if (lastWaiting < &waiting[MAX_WAITING]) {
                    *lastWaiting++ = found;
                } else {
                    WmDebugError(20);
                }
            }
        }
        found = WorldProbeChunk(chunk, probes[!g_WorldProbeSide], x, z);
        if (found != NULL) {
            for (other = next; other < lastWaiting; other++) {
                if (SAME_CHUNK(*other, found)) {
                    break;
                }
            }
            if (other >= lastWaiting) {
                if (lastWaiting < &waiting[MAX_WAITING]) {
                    *lastWaiting++ = found;
                } else {
                    WmDebugError(21);
                }
            }
        }
        for (probe = probes[0][0]; probe < probes[2][0]; probe += NUM_STEPS) {
            for (found = probe; found < probe + NUM_STEPS; found++) {
                if (found->chunkX == x && found->chunkZ == z && found->state == PROBE_WAITING) {
                    found->state = PROBE_OUTSIDE;
                }
            }
        }

        SetRotMatrix(&m);
        WorldActorsUpdateInChunk(chunk);
        WmSetTranslationVectorInScreenSpace(&origin);
        WorldLoadLightMatrix();
        WorldDrawTriangles(chunk->triangles, &chunk->triangles[chunk->numTriangles], chunk->normals,
                           WorldAllocPrims(chunk->numTriangles));
    }

    for (probe = probes[g_WorldProbeSide][0]; probe < probes[g_WorldProbeSide][0] + NUM_PROBES; probe += NUM_STEPS) {
        if (IS_LINE_FREE(probe)) {
            break;
        }
    }
    if (probe < probes[g_WorldProbeSide][0] + NUM_PROBES) {
        g_WorldPlayerPosition = probe->position;
        g_WorldPlayerPosition.vy = probe->height;
        WmSetPcEntityTerrainData(probe->ground);
        WorldPlayerSetPosition(&g_WorldPlayerPosition);
        position = &g_WorldPlayerPosition;
        if (g_WorldTrackRestart) {
            g_WorldTrackRestart = 0;
            WorldTrackFind(probe->chunk, probe->triangle);
        }
        g_WorldPlayerChunk = probe->chunk;
        g_WorldPlayerTriangle = probe->triangle;
        g_WorldPlayerDrawnTriangle = probe->triangle;
        BlendActorFacing(probe->direction);
    } else if (g_WorldProbeFrames >= 8) {
        // Nothing free on this side for a while, try the other one
        for (probe = *probes[!g_WorldProbeSide]; probe < probes[!g_WorldProbeSide][0] + NUM_PROBES;
             probe += NUM_STEPS) {
            if (IS_LINE_FREE(probe)) {
                break;
            }
        }
        if (probe < probes[!g_WorldProbeSide][0] + NUM_PROBES) {
            g_WorldPlayerPosition = probe->position;
            g_WorldPlayerPosition.vy = probe->height;
            WmSetPcEntityTerrainData(probe->ground);
            WorldPlayerSetPosition(&g_WorldPlayerPosition);
            position = &g_WorldPlayerPosition;
            if (g_WorldTrackRestart) {
                g_WorldTrackRestart = 0;
                WorldTrackFind(probe->chunk, probe->triangle);
            }
            g_WorldPlayerChunk = probe->chunk;
            g_WorldPlayerTriangle = probe->triangle;
            g_WorldPlayerDrawnTriangle = probe->triangle;
            BlendActorFacing(probe->direction);
            g_WorldProbeFrames = 0;
            g_WorldProbeSide = !g_WorldProbeSide;
        }
    }
    g_WorldPlayerReady = 1;
    if (position != NULL) {
        if (g_WorldPlayerStep) {
            g_WorldPlayerStep = STEP_NONE;
        }
    } else if (g_WorldPlayerStep == STEP_REQUESTED) {
        g_WorldPlayerStep = STEP_FORWARD;
    }
    g_WorldBridgeBlocked -= g_WorldBridgeBlocked > 0;

notLoaded:
    if (position == NULL) {
        WorldPlayerStepBack();
        if (WmGetPcEntityTerrainId() == 14) {
            g_WorldBridgeBlocked = 5;
        }
    }
    g_WorldProbeFrames++;

    WmExtractLoopCoordsTopBottomParts(camera, &cameraInChunk, &x, &z);
    WorldFindVisibleChunks(camera, angle, visible);
    previous = NULL;
    chunk = g_WorldChunks;
    while (chunk != NULL) {
        if (WorldGetChunkOffset(chunk, x, z, &dx, &dz) && visible[dz + 2][dx + 2]) {
            origin.vx = (dx << 13) - centerInChunk.vx;
            origin.vy = -centerInChunk.vy;
            origin.vz = (dz << 13) - centerInChunk.vz;
            WmSetTranslationVectorInScreenSpace(&origin);
            WorldTransformVertices(chunk->vertices, WorldGetCameraDistance());
            WorldActorsUpdateInChunk(chunk);
            WmSetTranslationVectorInScreenSpace(&origin);
            WorldLoadLightMatrix();
            WorldDrawTriangles(chunk->triangles, &chunk->triangles[chunk->numTriangles], chunk->normals,
                               WorldAllocPrims(chunk->numTriangles));
            if (previous != NULL) {
                previous->next = chunk->next;
            } else {
                g_WorldChunks = chunk->next;
            }
            chunk->next = NULL;
            if (first == NULL) {
                first = chunk;
                last = first;
            }
            if (last == NULL) {
                WmDebugError(19);
            }
            last->next = chunk;
            last = chunk;
            if (previous != NULL) {
                chunk = previous->next;
            } else {
                chunk = g_WorldChunks;
            }
        } else {
            previous = chunk;
            chunk = chunk->next;
        }
    }
    if (first != NULL && last != NULL) {
        last->next = g_WorldChunks;
        g_WorldChunks = first;
    }
}

s32 WorldBridgeIsBlocked(void) { return g_WorldBridgeBlocked; }

void WorldBridgeSetBlocked(s32 frames) { g_WorldBridgeBlocked = frames; }

void WorldPlayerMoved(void) {}

void InitWorldState(void) {
    WmInitLoadMapFileStruct();
    InitChunkNodePool();
    InitChunkPool();
    g_WorldTrackRestart = 0;
    g_WorldPlayerReady = 0;
    g_WorldPlayerChunk = NULL;
    g_WorldPlayerTriangle = NULL;
    g_WorldBlocksLoaded = 1;
    g_WorldPlayerStep = 0;
    g_WorldPlayerStepDistance = 0;
    g_WorldBridgeBlocked = 0;
}

void WmAbortMapLoadingWrapper(void) { WmAbortMapLoading(); }

// Gives up the block which is being read, unless it has already arrived
void WmAbortMapLoading(void) {
    WorldBlock* block;
    WorldBlock* previous;
    WorldBlock* head;

    g_WorldBlocksLoaded = 0;
    if (g_WorldLoadingBlock >= 0) {
        if (g_WorldBlockTimer >= g_WorldFrameSteps * BLOCK_LOADING_FRAMES) {
            previous = NULL;
            SystemCdromAbortLoading();
            block = g_WorldWaitingBlocks;
            while (block != NULL) {
                if (block == &g_WorldBlocks[g_WorldLoadingBlock]) {
                    break;
                }
                previous = block;
                block = block->next;
            }
            if (block == NULL) {
                WmDebugError(13);
            }
            if (previous != NULL) {
                previous->next = block->next;
            } else {
                g_WorldWaitingBlocks = block->next;
            }
            head = g_WorldFreeBlocks;
            g_WorldFreeBlocks = block;
            g_WorldBlockTimer = 0;
            g_WorldLoadingBlock = -1;
            block->next = head;
        }
    }
}
