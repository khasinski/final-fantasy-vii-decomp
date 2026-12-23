//! PSYQ=3.3 CC1=2.6.3
#include "reito.h"

extern s32 g_MagicIceSize;            // of the vertex pool
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];

// Sorts the shards by height, the lowest first: they fall in this order.
void MagicSortShards(void) {
    MagicShardFace* faces;
    SVECTOR* vertex;
    u8* vertices;
    s16 lowest;
    s16 shard;
    s16 y;
    s16 i;
    s16 j;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardFalls[i] = 0;
        g_MagicShardOffsets[i].vx = g_MagicShardOffsets[i].vy = g_MagicShardOffsets[i].vz = 0;
    }
    for (i = 0; i < SHARD_COUNT; i++) {
        vertices = (u8*)g_MagicIceVertices;
        faces = (MagicShardFace*)(vertices + g_MagicIceSize);
        faces = (MagicShardFace*)((s32*)faces + 1);
        lowest = -0x8000;
        for (j = 0; j < SHARD_COUNT; j++) {
            if (g_MagicShardFalls[j] == 0) {
                vertex = (SVECTOR*)(vertices + faces[j].v0);
                y = vertex->vy;
                if (y > lowest) {
                    lowest = y;
                    shard = j;
                }
            }
        }
        g_MagicShardOrder[i] = shard;
        g_MagicShardFalls[shard] = 1;
    }
    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardFalls[i] = 0;
    }
}
