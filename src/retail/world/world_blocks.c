//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define BLOCK_SIZE 0xB800
#define BLOCK_SECTORS 23
#define NUM_LOADED_BLOCKS 4

typedef struct WorldBlock {
    struct WorldBlock* next;
    s16 id;
    s16 index;
} WorldBlock;

typedef struct {
    s32 sector;
    s32 size;
} WorldFile;

extern u8 g_WorldMapColumns[]; // in blocks, for each map
extern u8 g_WorldMapRows[];
extern WorldFile g_WorldMapQuarters[]; // files with groups of four blocks, one for each position
extern s32 g_WorldProgress;
extern u_long* g_WorldBlockData;
extern WorldBlock g_WorldBlocks[];
extern WorldBlock* g_WorldFreeBlocks;
extern WorldBlock* g_WorldLoadedBlocks;

// Loads the four blocks around the player. Parts of the map change with the progress of the story
void WorldLoadFirstBlocks(void) {
    VECTOR position;
    s32 x;
    s32 z;
    s32 map;
    s32 quarter;
    s32 i;
    s32 j;

    WmGetPosFromPcEntity(&position);
    x = (position.vx - 0x4000) >> 15;
    z = (position.vz - 0x4000) >> 15;
    map = WmGetWmId();
    if (map == WORLD_MAP_UNDERWATER) {
        x -= 3;
        z -= 2;
    }
    if (x < 0) {
        x += g_WorldMapColumns[map];
    }
    if (z < 0) {
        z += g_WorldMapRows[map];
    }
    quarter = g_WorldMapColumns[map] * z + x;
    if (map == WORLD_MAP_OVERWORLD) {
        if (g_WorldProgress > 0 && x >= 4 && x < 6 && z >= 4 && z < 6) {
            quarter = (z - 4) * 2 + (x - 4) + 63;
        }
        if (g_WorldProgress > 1 && x >= 4 && x < 7 && z >= 3 && z < 5) {
            quarter = (z - 3) * 3 + (x - 4) + 67;
        }
        if (g_WorldProgress > 2 && x >= 5 && x < 7 && z >= 5) {
            quarter = (z - 5) * 2 + (x - 5) + 73;
        }
        if (g_WorldProgress > 3 && x >= 1 && x < 4 && z >= 4 && z < 6) {
            quarter = (z - 4) * 3 + (x - 1) + 77;
        }
    }
    SystemLoadFileBySector(g_WorldMapQuarters[map].sector + quarter * (NUM_LOADED_BLOCKS * BLOCK_SECTORS),
                           NUM_LOADED_BLOCKS * BLOCK_SIZE, g_WorldBlockData, NULL);
    while (SystemCdromReadChain()) {
    }
    g_WorldFreeBlocks = &g_WorldBlocks[NUM_LOADED_BLOCKS];
    g_WorldLoadedBlocks = g_WorldBlocks;
    g_WorldBlocks[NUM_LOADED_BLOCKS - 1].next = NULL;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            g_WorldBlocks[i * 2 + j].id = map == WORLD_MAP_UNDERWATER ? ((z + i) % 4 + 2) * 9 + (x + j) % 3 + 3
                                          : map == WORLD_MAP_SNOW     ? ((z + i) & 1) * 9 + ((x + j) & 1)
                                                                      : (z + i) % 7 * 9 + (x + j) % 9;
        }
    }
}
