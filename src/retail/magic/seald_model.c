//! PSYQ=3.3 CC1=2.6.3
#include "seald.h"
#include "spad_stack.h"
#include "effect_prims.h"
#include <psxsdk/inline_c.h>

#define SHARD g_MagicSealShards[faces]
#define FADE_FRAMES 8
#define FRONT_FACES 128 // they are wound the other way round

extern MagicShard g_MagicSealShards[];

// Every face starts away from the model, somewhere along its normal, and has to get back.
static ModelFaceFT4* ScatterFaces(ShatterWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    s32 i;
    s32 faces = work->faces;
    s32 count = *list;
    s32 distance;
    s32 step;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* c;

    for (i = 0; i < count; faces++, face++, i++) {
        a = MODEL_VERTEX(pool, (u16)face->v0);
        b = MODEL_VERTEX(pool, (u16)face->v1);
        c = MODEL_VERTEX(pool, (u16)face->v2);
        work->edges[0].vx = b->vx - c->vx;
        work->edges[0].vy = b->vy - c->vy;
        work->edges[0].vz = b->vz - c->vz;
        work->edges[1].vx = a->vx - b->vx;
        work->edges[1].vy = a->vy - b->vy;
        work->edges[1].vz = a->vz - b->vz;
        distance = rand() % 4000 + 1000;
        step = distance / FLIGHT_FRAMES;
        OuterProduct12(&work->edges[0], &work->edges[1], &work->normal);
        VectorNormal(&work->normal, &work->normal);
        if (i < FRONT_FACES) {
            work->normal.vx = -work->normal.vx;
            work->normal.vy = -work->normal.vy;
            work->normal.vz = -work->normal.vz;
        }
        SHARD.offset.vx = (distance * work->normal.vx) >> 12;
        SHARD.offset.vy = (distance * work->normal.vy) >> 12;
        SHARD.offset.vz = (distance * work->normal.vz) >> 12;
        SHARD.velocity.vx = (step * work->normal.vx) >> 12;
        SHARD.velocity.vy = (step * work->normal.vy) >> 12;
        SHARD.velocity.vz = (step * work->normal.vz) >> 12;
    }
    work->faces = faces;
    return (ModelFaceFT4*)face;
}

void MagicScatterModel(ShatterWork* work) {
    u8* pool = MODEL_POOL(work->model);
    void* list = pool + *work->model;

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    ScatterFaces(work, pool, list);
    ResetSpadStack();
}

static ModelFaceFT4* AddShardsFT3(ShatterWork* work, u8* pool, u16* list, s32 frame) {
    ModelFaceFT3* face;
    s32 faces = work->faces;
    s32 count = *list;
    s32 shift = 14 - work->otLen;
    POLY_FT3* prim;
    s32 rgb;
    s32 x;
    s32 y;
    s32 z;
    s32 i;

    if (frame < FADE_FRAMES) {
        rgb = frame * 0x0F0F0F;
        rgb |= (MODEL_FT3_CODE | PRIM_TRANS) << 24;
    } else {
        rgb = MODEL_GREY(MODEL_FT3_CODE | PRIM_TRANS, 0x80);
    }
    face = (ModelFaceFT3*)(list + 2);
    prim = work->prim;
    for (i = 0; i < count; i++, faces++, face++) {
        work->vertices[0] = *MODEL_VERTEX(pool, (u16)face->v0);
        work->vertices[1] = *MODEL_VERTEX(pool, (u16)face->v1);
        work->vertices[2] = *MODEL_VERTEX(pool, (u16)face->v2);
        x = SHARD.offset.vx;
        y = SHARD.offset.vy;
        z = SHARD.offset.vz;
        if (!g_BattlePaused) {
            SHARD.offset.vx -= SHARD.velocity.vx;
            SHARD.offset.vy -= SHARD.velocity.vy;
            SHARD.offset.vz -= SHARD.velocity.vz;
        }
        work->vertices[0].vx += x;
        work->vertices[0].vy += y;
        work->vertices[0].vz += z;
        work->vertices[1].vx += x;
        work->vertices[1].vy += y;
        work->vertices[1].vz += z;
        work->vertices[2].vx += x;
        work->vertices[2].vy += y;
        work->vertices[2].vz += z;
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setPolyFT3(prim);
        PRIM_WORD(prim->r0) = rgb;
        PRIM_WORD(prim->u1) = face->uv1 | work->tpage;
        PRIM_WORD(prim->u0) = face->uv0;
        gte_nclip();
        PRIM_HALF(prim->u2) = face->uv2;
        gte_stopz(&work->opz);
        gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
        gte_avsz3();
        gte_stotz(&work->otz);
        addPrim(&work->ot[work->otz >> shift], prim);
        prim++;
    }
    work->faces = faces;
    work->prim = prim;
    return (ModelFaceFT4*)face;
}

void* MagicAddScatteredModel(ShatterWork* work, s32 frame) {
    u8* pool = MODEL_POOL(work->model);
    void* list = pool + *work->model;

    work->tpage = *(u32*)list & 0xFFFF0000;
    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    AddShardsFT3(work, pool, list, frame);
    ResetSpadStack();
    return work->prim;
}
