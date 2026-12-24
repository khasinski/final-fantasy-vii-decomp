//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"
#include "spad_stack.h"
#include <psxsdk/inline_c.h>

#define SHARD g_MagicShards[faces]

#define SET_SHARD()                                                                                                    \
    SHARD.pos.vy = y;                                                                                                  \
    y = (y * y) / step;                                                                                                \
    SHARD.pos.vx = x;                                                                                                  \
    SHARD.pos.vz = z;                                                                                                  \
    SHARD.pos.pad = y;                                                                                                 \
    SHARD.rotation.vx = SHARD.rotation.vy = SHARD.rotation.vz = SHARD.rotation.pad = 0;                                \
    rnd = rand();                                                                                                      \
    SET_SPIN(SHARD, rnd, 16);                                                                                          \
    SHARD.speed = (y + speed) * ((rnd & 1) + 3);

static ModelFaceFT4* BreakFacesFT3(RockWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    s32 count = *list;
    s32 speed = work->speed;
    s32 step = 7000 * 7000 / work->opz;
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
    return (ModelFaceFT4*)face;
}

static ModelFaceG3* BreakFacesFT4(RockWork* work, u8* pool, u16* list) {
    ModelFaceFT4* face = (ModelFaceFT4*)(list + 2);
    s32 count = *list;
    s32 speed = work->speed;
    s32 step = 3250 * 3250 / work->opz;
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
    return (ModelFaceG3*)face;
}

// The pieces start where the vertices of `ot`, the shape the rock ends up in, are.
void MagicBreakRock(RockWork* work) {
    u8* pool = (u8*)work->ot;
    void* list = MODEL_POOL(work->model) + *work->model;

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    list = BreakFacesFT3(work, pool, list);
    BreakFacesFT4(work, pool, list);
    ResetSpadStack();
}

void MagicRotateScale(SVECTOR* rotation, MATRIX* matrix, VECTOR* scale);

#define MOVE_SHARD()                                                                                                   \
    work->matrix.t[0] = ((work->middle.vx * scale) >> 12) + work->pos.vx;                                              \
    work->matrix.t[1] = ((work->middle.vy * scale) >> 12) + work->pos.vy;                                              \
    work->matrix.t[2] = ((work->middle.vz * scale) >> 12) + work->pos.vz;                                              \
    if (SHARD.pos.pad < frame) {                                                                                       \
        work->matrix.t[1] = SHARD.height + work->matrix.t[1];                                                          \
        if (!g_BattlePaused) {                                                                                         \
            SHARD.rotation.vx += SHARD.spinX;                                                                          \
            SHARD.rotation.vz += SHARD.spinZ;                                                                          \
            SHARD.height += SHARD.speed;                                                                               \
            SHARD.rotation.pad++;                                                                                      \
        }                                                                                                              \
    }                                                                                                                  \
    MagicRotateScale(&SHARD.rotation, &work->matrix, &work->scale)

// matrix = view * matrix
#define SET_SHARD_MATRIX()                                                                                             \
    gte_CompMatrix(&work->view, &work->matrix, &work->matrix);                                                         \
    gte_SetRotMatrix(&work->matrix);                                                                                   \
    gte_SetTransMatrix(&work->matrix)

static ModelFaceFT4* AddShardsFT3(RockWork* work, u8* pool, u16* list, s32 frame) {
    s32 fade;
    ModelFaceFT3* face;
    s32 i;
    s32 faces;
    POLY_FT3* prim;
    s32 count;
    s32 shift;
    u32 rgb;
    s32 scale;
    s32 life;

    fade = 0;
    rgb = MODEL_GREY(MODEL_FT3_CODE, 0x80);
    face = (ModelFaceFT3*)(list + 2);
    faces = work->faces;
    prim = work->prim;
    count = *list;
    shift = 14 - work->otLen;
    scale = work->scale.vx;
    life = work->life;

    for (i = 0; i < count; i++, faces++, face++) {
        if (SHARD.rotation.pad >= life) {
            fade = (SHARD.rotation.pad - life) * 0x0A0A0A;
            if (fade > 0x808080) {
                continue;
            }
        }
        work->middle = SHARD.pos;
        SET_VERTEX(0, face->v0);
        SET_VERTEX(1, face->v1);
        SET_VERTEX(2, face->v2);
        MOVE_SHARD();
        SET_SHARD_MATRIX();
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setPolyFT3(prim);
        if (SHARD.rotation.pad < life) {
            PRIM_WORD(prim->r0) = rgb;
        } else {
            PRIM_WORD(prim->r0) = (rgb - fade) | ((MODEL_FT3_CODE | PRIM_TRANS) << 24);
        }
        PRIM_WORD(prim->u1) = face->uv1 | work->tpage;
        PRIM_WORD(prim->u0) = face->uv0;
        gte_nclip();
        PRIM_HALF(prim->u2) = face->uv2;
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&work->otz);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->faces = faces;
    work->prim = prim;
    return (ModelFaceFT4*)face;
}

#include "rotate_scale.c" // here, because its functions stand at this place in the overlay

static ModelFaceG3* AddShardsFT4(RockWork* work, u8* pool, u16* list, s32 frame) {
    s32 fade;
    ModelFaceFT4* face;
    s32 i;
    s32 faces;
    POLY_FT4* prim;
    s32 count;
    s32 shift;
    u32 rgb;
    s32 scale;
    s32 life;

    fade = 0;
    rgb = MODEL_GREY(MODEL_FT4_CODE, 0x80);
    face = (ModelFaceFT4*)(list + 2);
    faces = work->faces;
    prim = work->prim;
    count = *list;
    shift = 14 - work->otLen;
    scale = work->scale.vx;
    life = work->life;

    for (i = 0; i < count; i++, faces++, face++) {
        if (SHARD.rotation.pad >= life) {
            fade = (SHARD.rotation.pad - life) * 0x0A0A0A;
            if (fade > 0x808080) {
                continue;
            }
        }
        work->middle = SHARD.pos;
        SET_VERTEX(0, face->v0);
        SET_VERTEX(1, face->v1);
        SET_VERTEX(2, face->v2);
        SET_VERTEX(3, face->v3);
        MOVE_SHARD();
        SET_SHARD_MATRIX();
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setPolyFT4(prim);
        if (SHARD.rotation.pad < life) {
            PRIM_WORD(prim->r0) = rgb;
        } else {
            PRIM_WORD(prim->r0) = (rgb - fade) | ((MODEL_FT4_CODE | PRIM_TRANS) << 24);
        }
        PRIM_WORD(prim->u1) = face->uv1 | work->tpage;
        PRIM_WORD(prim->u0) = face->uv0;
        gte_nclip();
        PRIM_HALF(prim->u2) = face->uv2;
        PRIM_HALF(prim->u3) = face->uv3;
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_ldv0(&work->vertices[3]);
            gte_rtps();
            gte_stsxy(&prim->x3);
            gte_avsz4();
            gte_stotz(&work->otz);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->faces = faces;
    work->prim = prim;
    return (ModelFaceG3*)face;
}

#define SHARDS_WORK RockWork
#include "shards_add.c"
