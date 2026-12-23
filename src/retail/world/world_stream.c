//! PSYQ=3.3 CC1=2.6.3
// Loads the blocks of the map around the player, then moves the player and the camera.
#include "world_private.h"

#define LOOK_AHEAD 8192
#define MAX_WAITING_BLOCKS 3
#define MAX_WAITING_FRAMES 300

enum { WAIT_START = 1, WAIT_END = 4 };
enum { PLAYER_STEPS_FORWARD = 1 };

extern s32 g_WorldBlocksLoaded; // the first ones: from now on the others follow the player
extern s32 g_WorldWaitingFrames;
extern s32 g_WorldReloadRequested;
extern s32 g_WorldPlayerReady;
extern s32 g_WorldPlayerStep;
extern s32 g_WorldPlayerStepDistance;
extern s32 g_WorldPaletteDistance;
extern s32 g_WorldCenterDistance;

void WmGetPos2FromPcEntity(VECTOR* position);
void WmQueueBlocksAroundPos(VECTOR* position);
void WmRequestVisibleChunks(VECTOR* position, s16 angle);
void WmLoadClosestMapFileBlock(s16 chunkX, s16 chunkZ);
void UpdateRegionLoad(void);
void WorldChunksFill(void);
s16 WmGetNumberOfMapToLoad(void);
void WorldWaitForBlocks(s32 state);
void WmMovePcEntityByDistance(s32 distance);
void WorldPlayerMove(VECTOR* start, VECTOR* camera, VECTOR* end, s16 angle);
s32 WorldInputHasNoDelay(void);
void WorldPlayerMoved(void);

void WorldSetBlocksLoaded(void) { g_WorldBlocksLoaded = 1; }

s32 WorldAreBlocksLoaded(void) { return g_WorldBlocksLoaded; }

void WmUpdateStreamingAndCamera(s16 angle, s32 isDrawn) {
    VECTOR position;
    VECTOR moved;
    VECTOR previous;
    SVECTOR offset;
    VECTOR ahead;
    s16 chunkX;
    s16 chunkZ;
#if defined(RETAIL_USA) || defined(RETAIL_JP)
    s32 frames;
#endif

    WmSetPcEntityAsActiveEntity();
    WmGetPosFromPcEntity(&position);
    WmGetPos2FromPcEntity(&previous);
    if (g_WorldBlocksLoaded != 0) {
        offset.vx = offset.vy = 0;
        offset.vz = -LOOK_AHEAD;
        WmRotateVectorByYAngle(&offset, -angle);
        ahead.vx = offset.vx + position.vx;
        ahead.vy = position.vy;
        ahead.vz = offset.vz + position.vz;
        if (ahead.vx < 0) {
            ahead.vx += WORLD_WIDTH;
        } else if (ahead.vx > WORLD_WIDTH - 1) {
            ahead.vx -= WORLD_WIDTH;
        }
        if (ahead.vz < 0) {
            ahead.vz += WORLD_HEIGHT;
        } else if (ahead.vz > WORLD_HEIGHT - 1) {
            ahead.vz -= WORLD_HEIGHT;
        }
        WmQueueBlocksAroundPos(&ahead);
        WmRequestVisibleChunks(&position, angle);
        WmExtractLoopCoordsTopBottomParts(&ahead, NULL, &chunkX, &chunkZ);
        WmLoadClosestMapFileBlock(chunkX, chunkZ);
        UpdateRegionLoad();
        WorldChunksFill();
#if defined(RETAIL_USA) || defined(RETAIL_JP)
        // The game stops with a message when the disc cannot keep up for five seconds
        frames = g_WorldWaitingFrames;
        g_WorldWaitingFrames = (WmGetNumberOfMapToLoad() >= MAX_WAITING_BLOCKS) ? g_WorldWaitingFrames + 1 : 0;
        if (frames < MAX_WAITING_FRAMES) {
            if (g_WorldWaitingFrames >= MAX_WAITING_FRAMES) {
                WorldWaitForBlocks(WAIT_START);
            }
        } else if (g_WorldWaitingFrames == 0) {
            WorldWaitForBlocks(WAIT_END);
        }
#else
        g_WorldWaitingFrames = (WmGetNumberOfMapToLoad() >= MAX_WAITING_BLOCKS) ? g_WorldWaitingFrames + 1 : 0;
#endif
    }
    if (WorldGetEnterState() == ENTER_LEAVES) {
        WmMovePcEntityByDistance(0);
    } else if (g_WorldPlayerStep == PLAYER_STEPS_FORWARD) {
        WmMovePcEntityByDistance(g_WorldPlayerStepDistance);
    }
    WmGetPosFromPcEntity(&moved);
    g_WorldCenterDistance = 5500;
    g_WorldPaletteDistance = (WmGetWmId() == WORLD_MAP_UNDERWATER) ? 16000 : 0;
    if (isDrawn != 0) {
        WorldPlayerMove(&previous, &position, &moved, angle);
    }
    if (WorldInputHasNoDelay() != 0) {
        WorldPlayerMoved();
    }
}

void WorldReloadChunks(void) { g_WorldReloadRequested = 1; }

s32 WorldPlayerIsReady(void) { return g_WorldPlayerReady; }
