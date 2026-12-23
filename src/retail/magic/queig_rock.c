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
    if (rnd & 0x800) {                                                                                                 \
        SHARD.spinX = (rnd & 7) * 16;                                                                                  \
    } else {                                                                                                           \
        SHARD.spinX = -((rnd & 7) * 16);                                                                               \
    }                                                                                                                  \
    SHARD.height = 0;                                                                                                  \
    if (rnd & 0x204080) {                                                                                              \
        SHARD.spinZ = ((rnd >> 3) & 7) * 16;                                                                           \
    } else {                                                                                                           \
        SHARD.spinZ = -(((rnd >> 3) & 7) * 16);                                                                        \
    }                                                                                                                  \
    SHARD.speed = (y + speed) * ((rnd & 1) + 3);

static ModelFaceFT4* BreakFacesFT3(RockWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    s32 count = *list;
    s32 speed = work->speed;
    s32 step = 49000000 / work->opz;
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
    return (ModelFaceFT4*)face;
}

static ModelFaceG3* BreakFacesFT4(RockWork* work, u8* pool, u16* list) {
    ModelFaceFT4* face = (ModelFaceFT4*)(list + 2);
    s32 count = *list;
    s32 speed = work->speed;
    s32 step = 10562500 / work->opz;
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
    return (ModelFaceG3*)face;
}

// The pieces start where the vertices of `ot`, the shape the rock ends up in, are.
void MagicBreakRock(RockWork* work) {
    u8* pool = (u8*)work->ot;
    void* list = (u8*)(work->model + 1) + *work->model;

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    list = BreakFacesFT3(work, pool, list);
    BreakFacesFT4(work, pool, list);
    ResetSpadStack();
}

static void RotateShard(SVECTOR* rotation, MATRIX* matrix, VECTOR* scale);

#define SET_VERTEX(n, offset)                                                                                          \
    work->vertices[n] = *MODEL_VERTEX(pool, (u16)(offset));                                                            \
    work->vertices[n].vx -= work->middle.vx;                                                                           \
    work->vertices[n].vy -= work->middle.vy;                                                                           \
    work->vertices[n].vz -= work->middle.vz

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
    RotateShard(&SHARD.rotation, &work->matrix, &work->scale)

// matrix = view * matrix, moved to where the ground is
#define SET_SHARD_MATRIX()                                                                                             \
    gte_SetRotMatrix(&work->view);                                                                                     \
    gte_ldclmv(&work->matrix.m[0][0]);                                                                                 \
    gte_rtir();                                                                                                        \
    gte_stclmv(&work->matrix.m[0][0]);                                                                                 \
    gte_ldclmv(&work->matrix.m[0][1]);                                                                                 \
    gte_rtir();                                                                                                        \
    gte_stclmv(&work->matrix.m[0][1]);                                                                                 \
    gte_ldclmv(&work->matrix.m[0][2]);                                                                                 \
    gte_rtir();                                                                                                        \
    gte_stclmv(&work->matrix.m[0][2]);                                                                                 \
    gte_SetTransMatrix(&work->view);                                                                                   \
    gte_ldlv0(work->matrix.t);                                                                                         \
    gte_rt();                                                                                                          \
    gte_stlvl(work->matrix.t);                                                                                         \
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
            PRIM_WORD(prim->r0) = (rgb - fade) | ((MODEL_FT3_CODE | 2) << 24);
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

extern s16 g_MagicSineTable[]; // a quarter of the circle

static s32 Sine(s32 angle) {
    s32 value;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            value = g_MagicSineTable[angle];
        } else {
            value = g_MagicSineTable[0x800 - angle];
        }
    } else if (angle < 0xC00) {
        value = -g_MagicSineTable[angle - 0x800];
    } else {
        value = -g_MagicSineTable[0x1000 - angle];
    }
    return value;
}

static s32 Cosine(s32 angle) {
    s32 value;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            value = g_MagicSineTable[0x400 - angle];
        } else {
            value = -g_MagicSineTable[angle - 0x400];
        }
    } else if (angle < 0xC00) {
        value = -g_MagicSineTable[0xC00 - angle];
    } else {
        value = g_MagicSineTable[angle - 0xC00];
    }
    return value;
}

static void RotateShard(SVECTOR* rotation, MATRIX* matrix, VECTOR* scale) {
    s32 cx, cy, cz;
    s32 sx, sy, sz;
    s32 m00, m01, m02, m10, m11, m12, m20, m21, m22;

    cx = Cosine(rotation->vx);
    cy = Cosine(rotation->vy);
    cz = Cosine(rotation->vz);
    sx = Sine(rotation->vx);
    sy = Sine(rotation->vy);
    sz = Sine(rotation->vz);
    m00 = (((cz * cy) >> 12) * scale->vx) >> 12;
    m10 = ((((sz * cx) >> 12) - ((((cz * -sy) >> 12) * sx) >> 12)) * scale->vx) >> 12;
    m20 = ((((sz * sx) >> 12) + ((((cz * -sy) >> 12) * cx) >> 12)) * scale->vx) >> 12;
    m01 = (((-sz * cy) >> 12) * scale->vy) >> 12;
    m11 = ((((cz * cx) >> 12) + ((((sz * -sy) >> 12) * sx) >> 12)) * scale->vy) >> 12;
    m21 = ((((cz * sx) >> 12) - ((((sz * -sy) >> 12) * cx) >> 12)) * scale->vy) >> 12;
    m02 = (sy * scale->vz) >> 12;
    m12 = (((-cy * sx) >> 12) * scale->vz) >> 12;
    m22 = (((cy * cx) >> 12) * scale->vz) >> 12;
    matrix->m[0][0] = m00;
    matrix->m[1][0] = m10;
    matrix->m[2][0] = m20;
    matrix->m[0][1] = m01;
    matrix->m[1][1] = m11;
    matrix->m[2][1] = m21;
    matrix->m[0][2] = m02;
    matrix->m[1][2] = m12;
    matrix->m[2][2] = m22;
}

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
            PRIM_WORD(prim->r0) = (rgb - fade) | ((MODEL_FT4_CODE | 2) << 24);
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

void* MagicAddRock(RockWork* work, s32 frame) {
    u8* pool = (u8*)(work->model + 1);
    void* list = pool + *work->model;

    work->tpage = *(u32*)list & 0xFFFF0000;
    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    list = AddShardsFT3(work, pool, list, frame);
    AddShardsFT4(work, pool, list, frame);
    ResetSpadStack();
    return work->prim;
}
