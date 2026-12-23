//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include "spad_stack.h"

// A face that flies off along its normal.
typedef struct {
    s16 offset[3];
    s16 pad6;
    s16 velocity[3];
    s16 padE;
    s16 drag[3];
    s16 pad16;
} MagicShard;

extern MagicShard g_MagicShards[];

// The first 128 faces are wound the other way.
void* MagicInitBurstFaces(MagicIceWork* work, u8* vertices, s32* list) {
    MagicIceFace* face = (MagicIceFace*)(list + 1);
    s32 count = *list;
    s32 shard = work->shard;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* c;
    s32 speed;
    s32 i;

    for (i = 0; i < count; i++) {
        a = (SVECTOR*)(vertices + face->vertices[0]);
        b = (SVECTOR*)(vertices + face->vertices[1]);
        c = (SVECTOR*)(vertices + face->vertices[2]);
        work->edges[0].vx = b->vx - c->vx;
        work->edges[0].vy = b->vy - c->vy;
        work->edges[0].vz = b->vz - c->vz;
        work->edges[1].vx = a->vx - b->vx;
        work->edges[1].vy = a->vy - b->vy;
        work->edges[1].vz = a->vz - b->vz;
        OuterProduct12(&work->edges[0], &work->edges[1], &work->normal);
        VectorNormal(&work->normal, &work->normal);
        g_MagicShards[shard].offset[0] = g_MagicShards[shard].offset[1] = g_MagicShards[shard].offset[2] = 0;
        if (i < 128) {
            work->normal.vx = -work->normal.vx;
            work->normal.vy = -work->normal.vy;
            work->normal.vz = -work->normal.vz;
        }
        speed = rand() % 120 + 280;
        g_MagicShards[shard].velocity[0] = (speed * work->normal.vx) >> 12;
        g_MagicShards[shard].velocity[1] = (speed * work->normal.vy) >> 12;
        g_MagicShards[shard].velocity[2] = (speed * work->normal.vz) >> 12;
        speed = rand() % 12 + 9;
        g_MagicShards[shard].drag[0] = (speed * work->normal.vx) >> 12;
        g_MagicShards[shard].drag[1] = (speed * work->normal.vy) >> 12;
        g_MagicShards[shard].drag[2] = (speed * work->normal.vz) >> 12;
        shard++;
        face++;
    }
    work->shard = shard;
    return face;
}

void MagicInitBurst(MagicIceWork* work) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    s32* list = (s32*)(vertices + *model);

    work->shard = 0;
    SetSpadStack(SPAD_STACK);
    MagicInitBurstFaces(work, vertices, list + 2);
    ResetSpadStack();
}
