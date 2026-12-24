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
    SET_SPIN(SHARD, rnd, 12);                                                                                          \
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
        FACE_MIDDLE_3(face);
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
        FACE_MIDDLE_4(face);
        SET_SHARD();
    }
    work->faces = faces;
    return face;
}

void MagicBreakGround(GroundWork* work) {
    u8* pool = (u8*)work->ot; // not the table here, but the vertices to break it at
    void* list = MODEL_POOL(work->model) + *work->model;

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    list = BreakFacesFT3(work, pool, list);
    BreakFacesFT4(work, pool, list);
    ResetSpadStack();
}
