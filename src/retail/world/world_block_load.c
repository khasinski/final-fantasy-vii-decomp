//! PSYQ=3.3 CC1=2.6.3
// Reads the blocks of the map from the disc and unpacks the chunks in them.
#include "world_chunk.h"

#define BLOCK_DATA 0x80156000
#define BLOCK_BYTES 0xB800
#define BLOCK_SECTORS 23
#define BLOCK_COLUMNS 9
#define BLOCK_ROWS 7
#define BLOCK_LOADING_FRAMES 5
#define MAP_BLOCK_SIZE (4 * CHUNK_SIZE)
#define CHUNK_COLUMNS 36
#define CHUNK_ROWS 28
#define CHUNK_BYTES 0x1200
#define NUM_BLOCKS 9
#define NUM_BLOCK_REQUESTS 20
#define NUM_CHUNKS 32
#define NUM_CHUNK_REQUESTS 64
#define MAX_CHUNK_AGE 150

#define CHUNK_POSITION(chunk) (*(s32*)&(chunk)->x) // x and z together

typedef struct WorldChunkRequest {
    struct WorldChunkRequest* next;
    WorldChunk* chunk;
} WorldChunkRequest;

extern s32 g_WorldBlockData;
extern WorldBlock* g_WorldWaitingBlocks;
extern WorldBlock* g_WorldLoadedBlocks;
extern WorldBlock g_WorldBlockRequests[NUM_BLOCK_REQUESTS];
extern WorldBlock* g_WorldFreeBlockRequests;
extern WorldBlock* g_WorldWaitingBlockRequests;
extern s32 g_WorldBlockTimer; // frames until its triangles are unpacked
extern s32 g_WorldWaitingFrames;
extern s32 g_WorldFileBlock;
extern s32 g_WorldLoadingBlock;
extern s32 g_WorldProgress;
extern WorldChunkRequest g_WorldChunkRequests[NUM_CHUNK_REQUESTS];
extern WorldChunkRequest* g_WorldFreeChunkRequests;
extern WorldChunkRequest* g_WorldWaitingChunkRequests;
extern s32 g_WorldChunksFilled;
extern u8 g_WorldChunkData[NUM_CHUNKS][CHUNK_BYTES];
extern WorldChunk g_WorldChunkPool[NUM_CHUNKS];
extern WorldChunk* g_WorldFreeChunks;
extern WorldChunk* g_WorldWaitingChunks;
extern WorldChunk* g_WorldChunks;

WorldBlock* WmAssignRegionToNode(WorldBlock* request);
WorldBlock* WorldAllocBlock(void);
void WmMapLoadFinishedCallback(void);
void WmRemoveMutexPriority(s16 priority);
void WmStartLoadingMapFileBlock(WorldBlock* node);
void WorldRequestChunksOfBlock(WorldBlock* block);

void WmInitLoadMapFileStruct(void) {
    s16 i;

    g_WorldBlockData = BLOCK_DATA;
    for (i = 0; i < NUM_BLOCKS - 1; i++) {
        g_WorldBlocks[i].next = &g_WorldBlocks[i + 1];
    }
    g_WorldBlocks[i].next = NULL;
    g_WorldFreeBlocks = g_WorldBlocks;
    g_WorldWaitingBlocks = NULL;
    g_WorldLoadedBlocks = NULL;
    for (i = 0; i < NUM_BLOCK_REQUESTS - 1; i++) {
        g_WorldBlockRequests[i].next = &g_WorldBlockRequests[i + 1];
    }
    g_WorldBlockRequests[i].next = NULL;
    g_WorldFreeBlockRequests = g_WorldBlockRequests;
    g_WorldWaitingBlockRequests = NULL;
    g_WorldBlockTimer = 0;
    g_WorldWaitingFrames = 0;
    g_WorldFileBlock = 0;
    g_WorldLoadingBlock = -1;
    g_WorldProgress = 0;
}

s16 WmGetBlockIdByXZForPlanet(s16 x, s16 z) {
    s16 column;
    s16 row;

    column = x;
    row = z;
    if (x < 0) {
        column = x + BLOCK_COLUMNS;
    }
    if (column >= BLOCK_COLUMNS) {
        column -= BLOCK_COLUMNS;
    }
    if (z < 0) {
        row = z + BLOCK_ROWS;
    }
    if (row >= BLOCK_ROWS) {
        row -= BLOCK_ROWS;
    }
    return column + row * BLOCK_COLUMNS;
}

// Asks for the blocks around a position which are neither loaded nor waiting
void WmQueueBlocksAroundPos(VECTOR* position) {
    s32 x0;
    s32 z0;
    s32 x1;
    s32 z1;
    s32 x;
    s32 z;
    WorldBlock* requests;
    WorldBlock* request;
    WorldBlock* previous;
    WorldBlock* block;
    WorldBlock* last;

    x0 = (position->vx - MAP_BLOCK_SIZE / 2) / MAP_BLOCK_SIZE;
    z0 = (position->vz - MAP_BLOCK_SIZE / 2) / MAP_BLOCK_SIZE;
    x1 = (position->vx + MAP_BLOCK_SIZE / 2) / MAP_BLOCK_SIZE;
    z1 = (position->vz + MAP_BLOCK_SIZE / 2) / MAP_BLOCK_SIZE;
    requests = NULL;
    for (z = z0; z <= z1; z++) {
        for (x = x0; x <= x1; x++) {
            request = g_WorldFreeBlockRequests;
            if (request == NULL) {
                WmDebugError(10);
            }
            g_WorldFreeBlockRequests = request->next;
            request->next = requests;
            requests = request;
            request->id = WmGetBlockIdByXZForPlanet(x, z);
        }
    }
    block = g_WorldLoadedBlocks;
    last = NULL;
    while (block != NULL) {
        previous = NULL;
        request = requests;
        while (request != NULL) {
            if (request->id == block->id) {
                break;
            }
            previous = request;
            request = request->next;
        }
        if (request != NULL) {
            if (previous != NULL) {
                previous->next = request->next;
            } else {
                requests = request->next;
            }
            request->next = g_WorldFreeBlockRequests;
            g_WorldFreeBlockRequests = request;
            if (last != NULL) {
                last->next = block->next;
                block->next = g_WorldLoadedBlocks;
                g_WorldLoadedBlocks = block;
                block = last->next;
                continue;
            }
        }
        last = block;
        block = block->next;
    }
    block = g_WorldWaitingBlocks;
    while (block != NULL) {
        previous = NULL;
        request = requests;
        while (request != NULL) {
            if (request->id == block->id) {
                break;
            }
            previous = request;
            request = request->next;
        }
        if (request != NULL) {
            if (previous != NULL) {
                previous->next = request->next;
            } else {
                requests = request->next;
            }
            request->next = g_WorldFreeBlockRequests;
            g_WorldFreeBlockRequests = request;
        }
        block = block->next;
    }
    request = requests;
    while (request != NULL) {
        request = WmAssignRegionToNode(request);
    }
}

// Finds a place for the block and puts the request into the queue. Returns the next request of the list
WorldBlock* WmAssignRegionToNode(WorldBlock* request) {
    WorldBlock* block; // then the next request: they share a register
    s16 index;

    block = WorldAllocBlock();
    if (block != NULL) {
        index = block - g_WorldBlocks;
        request->index = index;
        g_WorldBlocks[index].id = request->id;
        block = request->next;
        request->next = g_WorldWaitingBlockRequests;
        g_WorldWaitingBlockRequests = request;
    } else {
        block = request->next;
        request->next = g_WorldFreeBlockRequests;
        g_WorldFreeBlockRequests = request;
    }
    return block;
}

// Returns a free block, or the one that has not been used for the longest time
WorldBlock* WorldAllocBlock(void) {
    WorldBlock* node;
    WorldBlock* prev;
    WorldBlock* head;

    if (g_WorldFreeBlocks != NULL) {
        node = g_WorldFreeBlocks;
        g_WorldFreeBlocks = node->next;
    } else {
        node = g_WorldLoadedBlocks;
        if (node != NULL) {
            prev = NULL;
            while (node->next != NULL) {
                prev = node;
                node = node->next;
            }
            if (prev != NULL) {
                prev->next = NULL;
            } else {
                node = NULL;
            }
        }
    }
    if (node != NULL) {
        head = g_WorldWaitingBlocks;
        g_WorldWaitingBlocks = node;
        node->next = head;
    }
    return node;
}

void WorldLoadRequestedBlock(WorldBlock* request, WorldBlock* previous) {
    WorldBlock* head;

    if (previous != NULL) {
        previous->next = request->next;
    } else {
        g_WorldWaitingBlockRequests = request->next;
    }
    WmStartLoadingMapFileBlock(request);

    head = g_WorldFreeBlockRequests;
    g_WorldFreeBlockRequests = request;
    request->next = head;
}

void WmLoadClosestMapFileBlock(s16 chunkX, s16 chunkZ) {
    WorldBlock* node;
    WorldBlock* prev;
    WorldBlock* best;
    WorldBlock* bestPrevious;
    s32 shortest;
    s32 distance;
    s32 dx;
    s32 dz;
    s32 row;
    s32 col;
    s16 idx;

    if (g_WorldBlockTimer != 0 || g_WorldWaitingBlockRequests == NULL) {
        return;
    }
    if (WmAddMutexPriority(0) == 0) {
        return;
    }
    bestPrevious = NULL;
    best = NULL;
    shortest = 0x7FFF;
    node = g_WorldWaitingBlockRequests;
    prev = NULL;
    while (node != NULL) {
        idx = node->id;
        row = idx / 4;
        col = idx - row * 4;
        dx = col - chunkX;
        if (dx <= 0) {
            dx = chunkX - col;
        }
        if (dx > CHUNK_COLUMNS / 2) {
            dx = CHUNK_COLUMNS - dx;
        }
        dz = row - chunkZ;
        if (dz <= 0) {
            dz = chunkZ - row;
        }
        if (dz > CHUNK_ROWS / 2) {
            dz = CHUNK_ROWS - dz;
        }
        distance = dx + dz;
        if (distance < shortest) {
            shortest = distance;
            best = node;
            bestPrevious = prev;
        }
        prev = node;
        node = node->next;
    }
    if (best == NULL) {
        WmDebugError(34);
    }
    WorldLoadRequestedBlock(best, bestPrevious);
}

void WmStartLoadingMapFileBlock(WorldBlock* node) {
    s32 map;
    s32 block;
    s32 column;
    s32 originalRow;
    s32 value;

    map = WmGetWmId();
    if (map == WORLD_MAP_OVERWORLD) {
        value = g_WorldProgress;
        // The blocks which change with the story are at the end of the file
        g_WorldFileBlock = value > 0 && node->id == 50    ? 63
                           : value >= 2 && node->id == 41 ? 64
                           : value >= 2 && node->id == 42 ? 65
                           : value >= 3 && node->id == 60 ? 66
                           : value >= 4 && node->id == 47 ? 67
                           : value >= 4 && node->id == 48 ? 68
                                                          : node->id;
    } else {
        g_WorldFileBlock = node->id;
    }
    block = g_WorldFileBlock;
    if (map == WORLD_MAP_UNDERWATER) {
        originalRow = block / 9;
        block = originalRow - 2;
        if (block < 0) {
            block = originalRow + 2;
        } else if (block >= 4) {
            block = originalRow - 6;
        }
        value = g_WorldFileBlock - g_WorldFileBlock / 9 * 9;
        column = value - 3;
        if (column < 0) {
            column = value;
        } else if (column >= 3) {
            column = value - 6;
        }
        block = block * 3 + column;
    } else if (map == WORLD_MAP_SNOW) {
        block = block / 9;
        if (block >= 3) {
            block -= 7;
        }
        if (block < 0) {
            block += 2;
        } else if (block >= 2) {
            block -= 2;
        }
        column = g_WorldFileBlock % 9;
        if (column >= 4) {
            column -= 9;
        }
        if (column < 0) {
            column += 2;
        } else if (column >= 2) {
            column -= 2;
        }
        block = block * 2 + column;
    }
    SystemLoadFileBySector(g_WorldMapFiles[map * 2 + FILE_SECTOR] + block * BLOCK_SECTORS, BLOCK_BYTES,
                           (u_long*)(node->index * BLOCK_BYTES + g_WorldBlockData), WmMapLoadFinishedCallback);
    SystemCdromReadChain();
    g_WorldBlockTimer = g_WorldFrameSteps * BLOCK_LOADING_FRAMES;
    g_WorldLoadingBlock = node->index;
}

// Moves a block which has arrived to the loaded ones
void UpdateRegionLoad(void) {
    WorldBlock* node;
    WorldBlock* prev;
    WorldBlock* head;
    s32 tick;

    if (g_WorldBlockTimer >= g_WorldFrameSteps * BLOCK_LOADING_FRAMES) {
        SystemCdromReadChain();
    }
    if (g_WorldBlockTimer < g_WorldFrameSteps * BLOCK_LOADING_FRAMES && g_WorldLoadingBlock >= 0) {
        node = g_WorldWaitingBlocks;
        prev = NULL;
        while (node != NULL) {
            if (node == &g_WorldBlocks[g_WorldLoadingBlock]) {
                break;
            }
            prev = node;
            node = node->next;
        }
        if (node == NULL) {
            WmDebugError(11);
        }
        if (prev != NULL) {
            prev->next = node->next;
        } else {
            g_WorldWaitingBlocks = node->next;
        }
        head = g_WorldLoadedBlocks;
        g_WorldLoadedBlocks = node;
        node->next = head;
        WorldRequestChunksOfBlock(node);
        g_WorldLoadingBlock = -1;
    }
    tick = 0;
    if (g_WorldBlockTimer != 0) {
        tick = g_WorldBlockTimer < g_WorldFrameSteps * BLOCK_LOADING_FRAMES;
    }
    g_WorldBlockTimer -= tick;
}

void WmMapLoadFinishedCallback(void) {
    if (g_WorldLoadingBlock >= 0) {
        g_WorldBlockTimer = (g_WorldFrameSteps * BLOCK_LOADING_FRAMES) - 1;
        WmRemoveMutexPriority(0);
    }
}

s16 WmGetNumberOfMapToLoad(void) {
    WorldBlock* p;
    s32 count;

    p = g_WorldWaitingBlocks;
    count = 0;
    if (p != NULL) {
        do {
            p = p->next;
            count++;
        } while (p != NULL);
    }

    return count;
}

void InitChunkNodePool(void) {
    s16 i;

    for (i = 0; i < NUM_CHUNK_REQUESTS - 1; i++) {
        g_WorldChunkRequests[i].next = &g_WorldChunkRequests[i + 1];
    }
    g_WorldChunkRequests[i].next = NULL;
    g_WorldFreeChunkRequests = g_WorldChunkRequests;
    g_WorldWaitingChunkRequests = NULL;
    g_WorldChunksFilled = 0;
}

WorldBlock* WmGetElementWithBlockIdAndSetItFirst(s16 id) {
    WorldBlock* node;
    WorldBlock* prev;
    WorldBlock* head;
    WorldBlock* next;

    node = g_WorldLoadedBlocks;
    prev = NULL;
    while (node != NULL) {
        if (node->id == id) {
            break;
        }
        prev = node;
        node = node->next;
    }
    if (node != NULL && prev != NULL) {
        next = node->next;
        head = g_WorldLoadedBlocks;
        g_WorldLoadedBlocks = node;
        prev->next = next;
        node->next = head;
    }
    return node;
}

s32 IsRegionLoading(s16 id) {
    WorldBlock* node;

    node = g_WorldWaitingBlocks;
    while (node != NULL) {
        if (node->id == id) {
            break;
        }
        node = node->next;
    }
    return node != NULL;
}

// Asks for the ground of a chunk, unless somebody has already
void WorldRequestChunk(WorldChunk* chunk) {
    WorldChunkRequest* next;
    WorldChunkRequest* node;
    s32 coordinates;

    node = g_WorldWaitingChunkRequests;
    if (node != NULL) {
        coordinates = CHUNK_POSITION(chunk);
        while (node != NULL) {
            if (CHUNK_POSITION(node->chunk) == coordinates) {
                break;
            }
            node = node->next;
        }
        if (node != NULL) {
            return;
        }
    }
    if (g_WorldFreeChunkRequests == NULL) {
        WmDebugError(22);
    }
    node = g_WorldFreeChunkRequests;
    next = node->next;
    node->next = g_WorldWaitingChunkRequests;
    g_WorldWaitingChunkRequests = node;
    node->chunk = chunk;
    g_WorldFreeChunkRequests = next;
}

void WorldRequestChunksOfBlock(WorldBlock* block) {
    WorldChunk* chunk;

    chunk = g_WorldWaitingChunks;
    while (chunk != NULL) {
        if ((chunk->z >> 2) * BLOCK_COLUMNS + (chunk->x >> 2) == block->id) {
            WorldRequestChunk(chunk);
        }
        chunk = chunk->next;
    }
}

void WmLzsDecompress(s32* source, u8* target) {
    u8* in;
    s32 count;
    s32 flags;
    u8* start;
    u8* end;
    s32 back;
    s32 length;
    s32 pos;
    u8* copy;
    u8* copyEnd;

    in = (u8*)source;
    count = 0;
    start = target;
    end = in + *source + 3;
    in += 4;
    while (1) {
        if (count == 0) {
            count = 8;
            if (in >= end) {
                return;
            }
            flags = *in++;
        }
        if (flags & 1) {
            if (in >= end) {
                return;
            }
            *target++ = *in++;
        } else {
            if (in >= end) {
                return;
            }
            back = *in++;
            length = *in++;
            back |= (length & 0xF0) << 4;
            pos = target - start + 0xFEE;
            copy = target - ((pos - back) & 0xFFF);
            copyEnd = target + (length & 0xF) + 3;
            while (copy < start) {
                *target++ = 0;
                copy++;
            }
            while (target < copyEnd) {
                *target++ = *copy++;
            }
        }
        flags >>= 1;
        count--;
    }
}

void WmLoadChunkGeometry(WorldChunk* chunk, WorldBlock* node) {
    u32* file;
    u8* buffer;
    s16 count;

    file = (u32*)((node - g_WorldBlocks) * BLOCK_BYTES + g_WorldBlockData);
    buffer = g_WorldChunkData[chunk - g_WorldChunkPool];
    WmLzsDecompress((s32*)&file[file[((chunk->z & 3) * 4) | (chunk->x & 3)] >> 2], buffer);
    chunk->triangles = (WorldTriangle*)(buffer + 4);
    count = ((u16*)buffer)[0];
    chunk->numTriangles = count;
    chunk->vertices = (SVECTOR*)&chunk->triangles[count];
    chunk->normals = &chunk->vertices[((s16*)buffer)[1]];
}

// Unpacks the ground of the waiting chunks whose blocks are loaded
void WorldChunksFill(void) {
    WorldChunk* chunk;
    WorldChunk* prev;
    WorldChunkRequest* cursor;
    WorldChunkRequest* freeNode;
    WorldChunkRequest* pending;
    s32 block;
    s32 flags;
    WorldChunkRequest* next;
    WorldBlock* region;

    cursor = g_WorldWaitingChunkRequests;
    if (cursor != NULL) {
        do {
            if (cursor->chunk == NULL) {
                WmDebugError(12);
            }
            pending = cursor;
            region = g_WorldLoadedBlocks;
            block = (pending->chunk->z >> 2) * 9 + (pending->chunk->x >> 2);
            if (region != NULL) {
                while (region != NULL) {
                    if (region->id == block) {
                        break;
                    }
                    region = region->next;
                }
                if (region != NULL) {
                    prev = NULL;
                    WmLoadChunkGeometry(pending->chunk, region);
                    chunk = g_WorldWaitingChunks;
                    while (chunk != NULL) {
                        if (chunk == pending->chunk) {
                            break;
                        }
                        prev = chunk;
                        chunk = chunk->next;
                    }
                    if (chunk == NULL) {
                        WmDebugError(23);
                    }
                    if (prev != NULL) {
                        prev->next = chunk->next;
                    } else {
                        g_WorldWaitingChunks = chunk->next;
                    }
                    chunk->next = g_WorldChunks;
                    next = pending->next;
                    freeNode = g_WorldFreeChunkRequests;
                    g_WorldChunks = chunk;
                    g_WorldFreeChunkRequests = pending;
                    pending->next = freeNode;
                    g_WorldWaitingChunkRequests = next;
                }
            }
            cursor = g_WorldWaitingChunkRequests;
            flags = g_WorldChunksFilled;
        } while (cursor != NULL && flags == 0);
    }
    g_WorldChunksFilled = 1;
}

// Drops the chunks which have waited for too long and returns the number of the others.
// The number of vertices holds the age of a chunk without data
s32 ExpireChunks(void) {
    WorldChunk* chunk;
    WorldChunk* prev;
    WorldChunkRequest* node;
    WorldChunkRequest* nodePrev;
    WorldChunk* freeChunk;
    WorldChunkRequest* freeNode;
    s32 live;
    u16 age;

    live = 0;
    chunk = g_WorldWaitingChunks;
    prev = NULL;
    while (chunk != NULL) {
        age = chunk->numVertices;
        chunk->numVertices = age + 1;
        if ((s16)age >= MAX_CHUNK_AGE) {
            if (prev != NULL) {
                prev->next = chunk->next;
            } else {
                g_WorldWaitingChunks = chunk->next;
            }
            node = g_WorldWaitingChunkRequests;
            freeChunk = g_WorldFreeChunks;
            nodePrev = NULL;
            g_WorldFreeChunks = chunk;
            chunk->next = freeChunk;
            while (node != NULL) {
                if (node->chunk == chunk) {
                    break;
                }
                nodePrev = node;
                node = node->next;
            }
            if (node != NULL) {
                if (nodePrev != NULL) {
                    nodePrev->next = node->next;
                } else {
                    g_WorldWaitingChunkRequests = node->next;
                }
                freeNode = g_WorldFreeChunkRequests;
                g_WorldFreeChunkRequests = node;
                node->next = freeNode;
            }
            if (prev != NULL) {
                chunk = prev->next;
            } else {
                chunk = g_WorldWaitingChunks;
            }
        } else {
            prev = chunk;
            chunk = chunk->next;
            live++;
        }
    }
    return live;
}

void InitChunkPool(void) {
    s16 i;

    for (i = 0; i < NUM_CHUNKS - 1; i++) {
        g_WorldChunkPool[i].next = &g_WorldChunkPool[i + 1];
    }
    g_WorldChunkPool[i].next = NULL;
    g_WorldFreeChunks = g_WorldChunkPool;
    g_WorldWaitingChunks = NULL;
    g_WorldChunks = NULL;
}
