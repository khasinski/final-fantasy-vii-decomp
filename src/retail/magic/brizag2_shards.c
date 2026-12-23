//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"
#include "spad_stack.h"

typedef struct {
    u16 count;
    u16 pad;
} MagicFaceList;

typedef struct {
    u16 vertices[3];
    u8 rest[10];
} MagicTexturedTriangle;

typedef struct {
    u16 vertices[4];
    u8 rest[12];
} MagicTexturedQuad;

typedef struct {
    u16 vertices[3];
    u8 rest[14];
} MagicShadedTriangle;

typedef struct {
    u16 vertices[4];
    u8 rest[16];
} MagicShadedQuad;

void* MagicInitTexturedTriangles(MagicIceWork* work, u8* vertices, MagicFaceList* list) {
    s32 count = list->count;
    MagicTexturedTriangle* face = (MagicTexturedTriangle*)(list + 1);
    MagicShard* shard = work->shards;
    SVECTOR* vertex;
    s32 i;
    s32 random;
    s32 speed;
    s32 x;
    s32 y;
    s32 z;

    for (i = 0; i < count; i++, face++, shard++) {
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
        shard->center.vx = x;
        shard->center.vy = y;
        shard->center.vz = z;
        shard->angles[0] = shard->angles[1] = shard->angles[2] = shard->done = 0;
        random = rand();
        shard->spin.vx = (random & 7) * 16;
        shard->spin.vz = (random * 2) & 0x70;
        if (random & 0x800) {
            shard->spin.vx *= -1;
        }
        if (random & 0x204080) {
            shard->spin.vz *= -1;
        }
        shard->offset.vx = shard->offset.vy = shard->offset.vz = 0;
        work->direction.vx = x - work->center.vx;
        work->direction.vy = y - work->center.vy;
        work->direction.vz = z - work->center.vz;
        speed = VectorNormal(&work->direction, &work->direction) >> 12;
        speed += rand() % 160 + 132;
        shard->velocity[0] = (speed * work->direction.vx) >> 12;
        shard->velocity[1] = (speed * work->direction.vy) >> 12;
        shard->velocity[2] = (speed * work->direction.vz) >> 12;
        shard->gravity = rand() % 100 + 72;
    }
    work->shards = shard;
    return face;
}

void* MagicInitTexturedQuads(MagicIceWork* work, u8* vertices, MagicFaceList* list) {
    s32 count = list->count;
    MagicTexturedQuad* face = (MagicTexturedQuad*)(list + 1);
    MagicShard* shard = work->shards;
    SVECTOR* vertex;
    s32 i;
    s32 random;
    s32 speed;
    s32 x;
    s32 y;
    s32 z;

    for (i = 0; i < count; i++, face++, shard++) {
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
        vertex = (SVECTOR*)(vertices + face->vertices[3]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        shard->center.vx = x;
        shard->center.vy = y;
        shard->center.vz = z;
        shard->angles[0] = shard->angles[1] = shard->angles[2] = shard->done = 0;
        random = rand();
        shard->spin.vx = (random & 7) * 16;
        shard->spin.vz = (random * 2) & 0x70;
        if (random & 0x800) {
            shard->spin.vx *= -1;
        }
        if (random & 0x204080) {
            shard->spin.vz *= -1;
        }
        shard->offset.vx = shard->offset.vy = shard->offset.vz = 0;
        work->direction.vx = x - work->center.vx;
        work->direction.vy = y - work->center.vy;
        work->direction.vz = z - work->center.vz;
        speed = VectorNormal(&work->direction, &work->direction) >> 12;
        speed += rand() % 160 + 132;
        shard->velocity[0] = (speed * work->direction.vx) >> 12;
        shard->velocity[1] = (speed * work->direction.vy) >> 12;
        shard->velocity[2] = (speed * work->direction.vz) >> 12;
        shard->gravity = rand() % 100 + 72;
    }
    work->shards = shard;
    return face;
}

void* MagicInitShadedTriangles(MagicIceWork* work, u8* vertices, MagicFaceList* list) {
    s32 count = list->count;
    MagicShadedTriangle* face = (MagicShadedTriangle*)(list + 1);
    MagicShard* shard = work->shards;
    SVECTOR* vertex;
    s32 i;
    s32 random;
    s32 speed;
    s32 x;
    s32 y;
    s32 z;

    for (i = 0; i < count; i++, face++, shard++) {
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
        shard->center.vx = x;
        shard->center.vy = y;
        shard->center.vz = z;
        shard->angles[0] = shard->angles[1] = shard->angles[2] = shard->done = 0;
        random = rand();
        shard->spin.vx = (random & 7) * 16;
        shard->spin.vz = (random * 2) & 0x70;
        if (random & 0x800) {
            shard->spin.vx *= -1;
        }
        if (random & 0x204080) {
            shard->spin.vz *= -1;
        }
        shard->offset.vx = shard->offset.vy = shard->offset.vz = 0;
        work->direction.vx = x - work->center.vx;
        work->direction.vy = y - work->center.vy;
        work->direction.vz = z - work->center.vz;
        speed = VectorNormal(&work->direction, &work->direction) >> 12;
        speed += rand() % 160 + 132;
        shard->velocity[0] = (speed * work->direction.vx) >> 12;
        shard->velocity[1] = (speed * work->direction.vy) >> 12;
        shard->velocity[2] = (speed * work->direction.vz) >> 12;
        shard->gravity = rand() % 100 + 72;
    }
    work->shards = shard;
    return face;
}

void* MagicInitShadedQuads(MagicIceWork* work, u8* vertices, MagicFaceList* list) {
    s32 count = list->count;
    MagicShadedQuad* face = (MagicShadedQuad*)(list + 1);
    MagicShard* shard = work->shards;
    SVECTOR* vertex;
    s32 i;
    s32 random;
    s32 speed;
    s32 x;
    s32 y;
    s32 z;

    for (i = 0; i < count; i++, face++, shard++) {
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
        vertex = (SVECTOR*)(vertices + face->vertices[3]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 4;
        y /= 4;
        z /= 4;
        shard->center.vx = x;
        shard->center.vy = y;
        shard->center.vz = z;
        shard->angles[0] = shard->angles[1] = shard->angles[2] = shard->done = 0;
        random = rand();
        shard->spin.vx = (random & 7) * 16;
        shard->spin.vz = (random * 2) & 0x70;
        if (random & 0x800) {
            shard->spin.vx *= -1;
        }
        if (random & 0x204080) {
            shard->spin.vz *= -1;
        }
        shard->offset.vx = shard->offset.vy = shard->offset.vz = 0;
        work->direction.vx = x - work->center.vx;
        work->direction.vy = y - work->center.vy;
        work->direction.vz = z - work->center.vz;
        speed = VectorNormal(&work->direction, &work->direction) >> 12;
        speed += rand() % 160 + 132;
        shard->velocity[0] = (speed * work->direction.vx) >> 12;
        shard->velocity[1] = (speed * work->direction.vy) >> 12;
        shard->velocity[2] = (speed * work->direction.vz) >> 12;
        shard->gravity = rand() % 100 + 72;
    }
    work->shards = shard;
    return face;
}

// One shard for every face of a model.
void MagicInitShards(MagicIceWork* work) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    MagicFaceList* list = (MagicFaceList*)(vertices + *model);

    SetSpadStack(SPAD_STACK);
    list = MagicInitTexturedTriangles(work, vertices, list);
    list = MagicInitTexturedQuads(work, vertices, list);
    list = MagicInitShadedTriangles(work, vertices, list);
    MagicInitShadedQuads(work, vertices, list);
    ResetSpadStack();
}
