//! PSYQ=3.3 CC1=2.6.3
#include "world_chunk.h"

#define HALF_VIEW 0x380 // angle
#define MAX_WAITING_CHUNKS 16
#define CHUNK_COLUMNS 36
#define CHUNK_ROWS 28
#define BLOCK_COLUMNS 9

extern WorldChunk* g_WorldChunks;
extern WorldChunk* g_WorldFreeChunks;
extern WorldChunk* g_WorldWaitingChunks;
extern WorldBlock* g_WorldFreeBlockRequests;
extern VECTOR g_WorldCameraTarget;
extern s32 g_WorldCameraMoving;
extern s32 g_WorldChunksFilled;

WorldChunk* AllocChunk(void);
s32 ExpireChunks(void);
s32 IsRegionLoading(s16 id);
WorldBlock* WmAssignRegionToNode(WorldBlock* request);
WorldBlock* WmGetElementWithBlockIdAndSetItFirst(s16 id);
void WmSetTranslationVectorInScreenSpace(SVECTOR* position);
void WorldActorsForgetChunk(s16 x, s16 z);
void WorldRequestChunk(WorldChunk* chunk);

// Marks the chunks around a position that are inside the angle of view. The nearest nine always are
void WorldFindVisibleChunks(VECTOR* position, s32 angle, s32 (*visible)[5]) {
    MATRIX m;
    SVECTOR forward = {0, 0, 0xF000, 0};
    SVECTOR rotation = {0, 0, 0, 0};
    VECTOR offset;
    VECTOR chunk;
    VECTOR leftSide;
    VECTOR rightSide;
    VECTOR left;
    VECTOR right;
    VECTOR origin = {0, 0, 0, 0};
    long flag;
    s16 x;
    s16 z;

    TransMatrix(&m, &origin);
    SetTransMatrix(&m);
    rotation.vy = -angle + HALF_VIEW;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    RotTrans(&forward, &left, &flag);
    rotation.vy = -angle - HALF_VIEW;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    RotTrans(&forward, &right, &flag);
    offset.vx = (position->vx & (CHUNK_SIZE - 1)) - CHUNK_SIZE / 2;
    offset.vy = 0;
    offset.vz = (position->vz & (CHUNK_SIZE - 1)) - CHUNK_SIZE / 2;
    chunk.vy = 0;
    for (z = -2; z < 3; z++) {
        for (x = -2; x < 3; x++) {
            if (ABS(x) < 2 && ABS(z) < 2) {
                visible[z + 2][x + 2] = 1;
            } else {
                chunk.vx = x * CHUNK_SIZE - offset.vx;
                chunk.vz = z * CHUNK_SIZE - offset.vz;
                OuterProduct12(&left, &chunk, &leftSide);
                OuterProduct12(&right, &chunk, &rightSide);
                visible[z + 2][x + 2] = leftSide.vy < 0 && rightSide.vy > 0;
            }
        }
    }
}

// Gets the way from a chunk to another one, around the world. Returns whether they are at most two chunks apart
s32 WorldGetChunkOffset(WorldChunk* chunk, s16 x, s16 z, s16* dx, s16* dz) {
    s32 nearby;
    s32 distanceZ;

    *dx = (u16)chunk->x - x;
    if (*dx > 18) {
        *dx -= 36;
    } else if (*dx < -18) {
        *dx += 36;
    }
    *dz = (u16)chunk->z - z;
    if (*dz > 14) {
        *dz -= 28;
    } else if (*dz < -14) {
        *dz += 28;
    }
    nearby = 0;
    if (abs(*dx) < 3) {
        distanceZ = abs(*dz);
        nearby = distanceZ < 3;
    }
    return nearby;
}

// Asks for the ground which the camera sees and which is not loaded yet
void WmRequestVisibleChunks(VECTOR* position, s16 angle) {
    s32 visible[5][5];
    s16 chunkX;
    s16 chunkZ;
    s16 x;
    s16 z;
    WorldChunk* chunk;
    WorldBlock* request;
    s16 cx;
    s16 cz;
    s16 blockId;

    if (ExpireChunks() < MAX_WAITING_CHUNKS) {
        WmExtractLoopCoordsTopBottomParts(position, NULL, &chunkX, &chunkZ);
        WorldFindVisibleChunks(position, angle, visible);
        for (chunk = g_WorldChunks; chunk != NULL; chunk = chunk->next) {
            if (WorldGetChunkOffset(chunk, chunkX, chunkZ, &x, &z) != 0) {
                visible[z + 2][x + 2] = 0;
            }
        }
        for (chunk = g_WorldWaitingChunks; chunk != NULL; chunk = chunk->next) {
            if (WorldGetChunkOffset(chunk, chunkX, chunkZ, &x, &z) != 0) {
                visible[z + 2][x + 2] = 0;
            }
        }
        for (z = 0; z < 5; z++) {
            for (x = 0; x < 5; x++) {
                if (visible[z][x] != 0) {
                    cx = (x + (u16)chunkX) - 2;
                    if (cx < 0) {
                        cx = (x + (u16)chunkX) + 34;
                    } else if (cx >= 36) {
                        cx = (x + (u16)chunkX) - 38;
                    }
                    cz = ((u16)z + (u16)chunkZ) - 2;
                    if (cz < 0) {
                        cz = ((u16)z + (u16)chunkZ) + 26;
                    } else if (cz >= 28) {
                        cz = ((u16)z + (u16)chunkZ) - 30;
                    }
                    chunk = AllocChunk();
                    if (chunk != NULL) {
                        blockId = (cz >> 2) * BLOCK_COLUMNS + (cx >> 2);
                        chunk->z = cz;
                        chunk->x = cx;
                        if (WmGetElementWithBlockIdAndSetItFirst(blockId) != NULL) {
                            WorldRequestChunk(chunk);
                        } else if (IsRegionLoading(blockId) == 0) {
                            if (g_WorldFreeBlockRequests == NULL) {
                                WmDebugError(15);
                            }
                            request = g_WorldFreeBlockRequests;
                            request->id = blockId;
                            g_WorldFreeBlockRequests = request->next;
                            WmAssignRegionToNode(request);
                        }
                    }
                }
            }
        }
    }
}

// Returns a free chunk, or the one that has been loaded for the longest time
WorldChunk* AllocChunk(void) {
    WorldChunk* chunk;
    WorldChunk* previous;
    WorldChunk* head;

    chunk = NULL;
    if (g_WorldFreeChunks != NULL) {
        chunk = g_WorldFreeChunks;
        g_WorldFreeChunks = chunk->next;
    } else if (g_WorldChunks != NULL) {
        chunk = g_WorldChunks;
        previous = NULL;
        while (chunk->next != NULL) {
            previous = chunk;
            chunk = chunk->next;
        }
        if (previous != NULL) {
            previous->next = NULL;
        } else {
            g_WorldChunks = NULL;
        }
        WorldActorsForgetChunk(chunk->x, chunk->z);
    }
    if (chunk != NULL) {
        head = g_WorldWaitingChunks;
        g_WorldWaitingChunks = chunk;
        chunk->numVertices = 0;
        chunk->next = head;
    }
    return chunk;
}

void WmExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ) {
    if (chunkX != NULL) {
        *chunkX = position->vx >> CHUNK_SHIFT;
        if (*chunkX < 0) {
            *chunkX += CHUNK_COLUMNS;
        } else if (*chunkX >= CHUNK_COLUMNS) {
            *chunkX -= CHUNK_COLUMNS;
        }
    }
    if (chunkZ != NULL) {
        *chunkZ = position->vz >> CHUNK_SHIFT;
        if (*chunkZ < 0) {
            *chunkZ += CHUNK_ROWS;
        } else if (*chunkZ >= CHUNK_ROWS) {
            *chunkZ -= CHUNK_ROWS;
        }
    }
    if (inChunk != NULL) {
        inChunk->vx = position->vx & (CHUNK_SIZE - 1);
        inChunk->vy = 0;
        inChunk->vz = position->vz & (CHUNK_SIZE - 1);
    }
}

void WmLoopCoordsAroundWorld(VECTOR* position) {
    if (position != NULL) {
        if (position->vx > WORLD_WIDTH - 1) {
            position->vx -= WORLD_WIDTH;
        } else if (position->vx < 0) {
            position->vx += WORLD_WIDTH;
        }
        if (position->vz > WORLD_HEIGHT - 1) {
            position->vz -= WORLD_HEIGHT;
        } else if (position->vz < 0) {
            position->vz += WORLD_HEIGHT;
        }
    }
}

// The camera follows the player at once or, after a change of the vehicle, slowly
void WorldCameraFollow(VECTOR* position, s32 mode) {
    if (WmGetCameraView() != VIEW_BEHIND) {
        if (mode < 0) {
            g_WorldCameraMoving = 0;
        } else if (g_WorldChunksFilled != 0) {
            g_WorldCameraMoving |= mode;
        }
        if (g_WorldCameraMoving != 0) {
            if (position->vx - g_WorldCameraTarget.vx > WORLD_WIDTH / 2) {
                g_WorldCameraTarget.vx += WORLD_WIDTH;
            } else if (position->vx - g_WorldCameraTarget.vx < -WORLD_WIDTH / 2) {
                g_WorldCameraTarget.vx -= WORLD_WIDTH;
            }
            if (position->vz - g_WorldCameraTarget.vz > WORLD_HEIGHT / 2) {
                g_WorldCameraTarget.vz += WORLD_HEIGHT;
            } else if (position->vz - g_WorldCameraTarget.vz < -WORLD_HEIGHT / 2) {
                g_WorldCameraTarget.vz -= WORLD_HEIGHT;
            }
            g_WorldCameraTarget.vx = ((g_WorldCameraTarget.vx * 3) + position->vx) >> 2;
            g_WorldCameraTarget.vz = ((g_WorldCameraTarget.vz * 3) + position->vz) >> 2;
            WmLoopCoordsAroundWorld(&g_WorldCameraTarget);
            g_WorldCameraMoving =
                DISTANCE(position->vx, g_WorldCameraTarget.vx) + DISTANCE(position->vz, g_WorldCameraTarget.vz) > 10;
            return;
        }
        g_WorldCameraTarget = *position;
    }
}

void WorldGetCameraTarget(VECTOR* position) {
    if (position != NULL) {
        *position = g_WorldCameraTarget;
    }
}

void WorldGetCameraTargetInChunk(SVECTOR* inChunk) {
    if (inChunk != NULL) {
        WmExtractLoopCoordsTopBottomParts(&g_WorldCameraTarget, inChunk, NULL, NULL);
    }
}

void WorldSetCameraTranslation(SVECTOR* position) {
    if (WmGetCameraView() != VIEW_BEHIND) {
        WmSetTranslationVectorInScreenSpace(position);
    }
}
