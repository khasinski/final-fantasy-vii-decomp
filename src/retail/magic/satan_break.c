//! PSYQ=3.3 CC1=2.6.3
#include "satan_ground.h"
#include "spad_stack.h"

#define SHARD g_MagicShards[faces]

#define SET_SHARD()                                                                                                    \
    SHARD.pos.vy = y;                                                                                                  \
    y += 2254;                                                                                                         \
    y = y * y / step;                                                                                                  \
    SHARD.pos.vx = x;                                                                                                  \
    SHARD.pos.vz = z;                                                                                                  \
    SHARD.pos.pad = y;                                                                                                 \
    SHARD.rotation.vx = SHARD.rotation.vy = SHARD.rotation.vz = SHARD.rotation.pad = 0;                                \
    rnd = rand();                                                                                                      \
    y >>= 1;                                                                                                           \
    if (rnd & 0x800) {                                                                                                 \
        SHARD.spinX = (rnd & 7) * 12;                                                                                  \
    } else {                                                                                                           \
        SHARD.spinX = -((rnd & 7) * 12);                                                                               \
    }                                                                                                                  \
    SHARD.height = 0;                                                                                                  \
    if (rnd & 0x204080) {                                                                                              \
        SHARD.spinZ = ((rnd >> 3) & 7) * 12;                                                                           \
    } else {                                                                                                           \
        SHARD.spinZ = -(((rnd >> 3) & 7) * 12);                                                                        \
    }                                                                                                                  \
    SHARD.speed = -((y + 28) * ((rnd & 7) + 2));

static void* BreakFacesFT3(GroundWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    s32 step = 317532;
    s32 count = *list;
    s32 faces = work->faces;
    SVECTOR* vertex;
    s32 rnd;
    s32 x;
    s32 y;
    s32 z;
    s32 i;

    for (i = 0; i < count; faces++, face++, i++) {
        vertex = MODEL_VERTEX(pool, (u16)face->v0);
        x = vertex->vx;
        y = vertex->vy;
        z = vertex->vz;
        vertex = MODEL_VERTEX(pool, (u16)face->v1);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        vertex = MODEL_VERTEX(pool, (u16)face->v2);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        SET_SHARD();
    }
    work->faces = faces;
    return face;
}

static void* BreakFacesFT4(GroundWork* work, u8* pool, u16* list) {
    ModelFaceFT4* face = (ModelFaceFT4*)(list + 2);
    s32 step = 317532;
    s32 count = *(s32*)list;
    s32 faces = work->faces;
    SVECTOR* vertex;
    s32 rnd;
    s32 x;
    s32 y;
    s32 z;
    s32 i;

    for (i = 0; i < count; faces++, face++, i++) {
        vertex = MODEL_VERTEX(pool, (u16)face->v0);
        x = vertex->vx;
        y = vertex->vy;
        z = vertex->vz;
        vertex = MODEL_VERTEX(pool, (u16)face->v1);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        vertex = MODEL_VERTEX(pool, (u16)face->v2);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        vertex = MODEL_VERTEX(pool, (u16)face->v3);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        SET_SHARD();
    }
    work->faces = faces;
    return face;
}

void MagicBreakGround(GroundWork* work) {
    u8* pool = (u8*)work->ot; // not the table here, but the vertices to break it at
    s32 offset = *work->model + 4;
    void* list = (u8*)work->model + offset;

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    list = BreakFacesFT3(work, pool, list);
    BreakFacesFT4(work, pool, list);
    ResetSpadStack();
}
