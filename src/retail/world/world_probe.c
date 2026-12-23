//! PSYQ=3.3 CC1=2.6.3
#include "world_chunk.h"

#define NUM_DIRECTIONS 8
#define NUM_STEPS 5
#define MAX_STEP_HEIGHT 200
#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))

enum { PROBE_WAITING = 1, PROBE_FREE = 2, PROBE_BLOCKED = 3 };

// A place near the player where somebody could stand
typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ SVECTOR inChunk;
    /* 0x18 */ WorldChunk* chunk;
    /* 0x1C */ WorldTriangle* triangle;
    /* 0x20 */ s16 chunkX;
    /* 0x22 */ s16 chunkZ;
    /* 0x24 */ s16 state;
    /* 0x26 */ s16 unk26;
    /* 0x28 */ s16 height;
    /* 0x2A */ s16 ground;
    /* 0x2C */ s32 unk2C;
} WorldProbe; // size: 0x30

WorldStoredTriangle* WorldPlayerGetTriangles(void);
s32 WmGetModelIdFromActiveEntity(void);
s32 WorldGetControlMode(void);
s32 WorldPlayerIsRiding(void);

// Fills the places inside a chunk. Returns the first one that waits for another chunk
WorldProbe* WorldProbeChunk(WorldChunk* chunk, WorldProbe (*probes)[NUM_STEPS], s16 chunkX, s16 chunkZ) {
    VECTOR player;
    WorldProbe* waiting;
    s32 model;
    WorldStoredTriangle* triangles;
    WorldProbe* probe;
    s32 i;
    s32 isLineFree;

    waiting = NULL;
    WmGetPosFromPcEntity(&player);
    triangles = WorldPlayerGetTriangles();
    model = WmGetModelIdFromActiveEntity();
    i = 0;
    if (WorldGetControlMode() == 2 && WorldPlayerIsRiding()) {
        do {
            for (probe = probes[i]; probe < &probes[i][NUM_STEPS]; probe++) {
                if (probe->state == PROBE_WAITING) {
                    if (probe->chunkX == chunkX && probe->chunkZ == chunkZ) {
                        probe->chunk = chunk;
                        probe->height = player.vy;
                        if (WorldFindTriangle(chunk, &probe->inChunk, triangles, &probe->height, &probe->triangle,
                                              &probe->ground, model)) {
                            if (DISTANCE(probe->height, player.vy) < MAX_STEP_HEIGHT) {
                                probe->state = PROBE_FREE;
                            } else {
                                probe->state = PROBE_BLOCKED;
                            }
                        } else {
                            probe->state = PROBE_BLOCKED;
                        }
                    } else if (waiting == NULL) {
                        waiting = probe;
                    }
                }
            }
            isLineFree = probes[i][0].state == PROBE_FREE && probes[i][1].state == PROBE_FREE &&
                         probes[i][2].state == PROBE_FREE && probes[i][3].state == PROBE_FREE &&
                         probes[i][4].state == PROBE_FREE;
            if (i == 0 && isLineFree) {
                break;
            }
        } while (++i < NUM_DIRECTIONS);
    } else {
        do {
            for (probe = probes[i]; probe < &probes[i][NUM_STEPS]; probe++) {
                if (probe->state == PROBE_WAITING) {
                    if (probe->chunkX == chunkX && probe->chunkZ == chunkZ) {
                        probe->chunk = chunk;
                        probe->height = player.vy;
                        if (WorldFindTriangle(chunk, &probe->inChunk, triangles, &probe->height, &probe->triangle,
                                              &probe->ground, model)) {
                            probe->state = PROBE_FREE;
                        } else {
                            probe->state = PROBE_BLOCKED;
                        }
                    } else if (waiting == NULL) {
                        waiting = probe;
                    }
                }
            }
            isLineFree = probes[i][0].state == PROBE_FREE && probes[i][1].state == PROBE_FREE &&
                         probes[i][2].state == PROBE_FREE && probes[i][3].state == PROBE_FREE &&
                         probes[i][4].state == PROBE_FREE;
            if (i == 0 && isLineFree) {
                break;
            }
        } while (++i < NUM_DIRECTIONS);
    }
    return waiting;
}
