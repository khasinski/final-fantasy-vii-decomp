//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include "spad_stack.h"

// A face that comes loose, turns and falls.
typedef struct {
    SVECTOR center; // pad: the frame it comes loose in
    s16 angles[3];
    s16 age;
    s16 spinX;
    s16 height;
    s16 spinZ;
    s16 gravity;
} MagicShard;

extern MagicShard g_MagicShards[];

// The higher a face is, the later it goes.
void* MagicInitFallingFaces(MagicIceWork* work, u8* vertices, s32* list) {
    MagicIceFace* face = (MagicIceFace*)(list + 1);
    s32 shard = work->shard;
    s32 count = *list;
    s32 rate = 0x49DA40 / work->opz;
    s32 lag = work->lag;
    SVECTOR* vertex;
    s32 random;
    s32 x;
    s32 y;
    s32 z;
    s32 i;

    for (i = 0; i < count; i++) {
        vertex = (SVECTOR*)(vertices + face->vertices[0]);
        x = vertex->vx;
        y = vertex->vy;
        z = vertex->vz;
        vertex = (SVECTOR*)(vertices + face->vertices[1]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        vertex = (SVECTOR*)(vertices + face->vertices[2]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        g_MagicShards[shard].center.vx = x;
        g_MagicShards[shard].center.vy = y;
        g_MagicShards[shard].center.vz = z;
        y += 2200;
        y = (y * y) / rate;
        g_MagicShards[shard].center.pad = y;
        g_MagicShards[shard].angles[0] = g_MagicShards[shard].angles[1] = g_MagicShards[shard].angles[2] =
            g_MagicShards[shard].age = 0;
        random = rand();
        if (random & 0x800) {
            g_MagicShards[shard].spinX = (random & 7) * 12;
        } else {
            g_MagicShards[shard].spinX = -((random & 7) * 12);
        }
        g_MagicShards[shard].height = 0;
        if (random & 0x204080) {
            g_MagicShards[shard].spinZ = ((random >> 3) & 7) * 12;
        } else {
            g_MagicShards[shard].spinZ = -(((random >> 3) & 7) * 12);
        }
        g_MagicShards[shard].gravity = -((y + lag) * ((random & 3) + 2));
        shard++;
        face++;
    }
    work->shard = shard;
    return face;
}

void MagicInitFalling(MagicIceWork* work) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    s32* list = (s32*)(vertices + *model);

    work->shard = 0;
    SetSpadStack(SPAD_STACK);
    MagicInitFallingFaces(work, vertices, list + 2);
    ResetSpadStack();
}
