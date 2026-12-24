//! PSYQ=3.3 CC1=2.6.3
#include "debaria.h"
#include "effect_prims.h"
#include "spad_stack.h"
#include <psxsdk/inline_c.h>

#define SHARD g_MagicShards[barrier][faces]

extern s16 g_MagicSines[1025]; // the first quarter
extern s16 g_MagicShardFade[SHARD_FRAMES];

// The barrier is half a sphere with its rim at z 0: the shards of the middle break off first and fly fastest.
static ModelFaceG3* BreakFaces(ShardWork* work, u8* pool, s32* list) {
    ModelFaceG3* face = (ModelFaceG3*)(list + 1);
    s32 i = 0;
    s32 faces = work->faces;
    s32 barrier = work->barrier;
    s32 count = *list;
    s32 falloff = 25000;
    s32 random;
    SVECTOR* vertex;
    s32 x;
    s32 y;
    s32 z;

    for (; i < count; faces++, face++, i++) {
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
        SHARD.center.vx = x / 3;
        SHARD.center.vy = y / 3;
        z /= 3;
        SHARD.center.vz = z;
        z = z * z / falloff;
        SHARD.center.pad = 10 - z;
        SHARD.angle.vx = SHARD.angle.vy = SHARD.angle.vz = SHARD.angle.pad = 0;
        random = rand();
        if (random & 0x800) {
            SHARD.spinX = (random & 7) * 12;
        } else {
            SHARD.spinX = -((random & 7) * 12);
        }
        SHARD.distance = 0;
        if (random & 0x204080) {
            SHARD.spinZ = ((random >> 3) & 7) * 12;
        } else {
            SHARD.spinZ = -(((random >> 3) & 7) * 12);
        }
        SHARD.speed = (z + 8) * ((random & 3) + 8);
    }
    work->faces = faces;
    return face;
}

void MagicBreakBarrier(ShardWork* work) {
    u8* pool = MODEL_POOL(work->model);
    s32* list = (s32*)(pool + *work->model);

    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    BreakFaces(work, pool, list + 2);
    ResetSpadStack();
}

static ModelFaceG3* AddShards(ShardWork* work, u8* pool, s32* list, s32 frame) {
    ModelFaceG3* face = (ModelFaceG3*)(list + 1);
    s32 i = 0;
    s32 faces = work->faces;
    s32 barrier = work->barrier;
    POLY_G3* prim = work->prim;
    s32 count = *list;
    s32 shift = 14 - work->otLen;
    s32 fade;

    for (; i < count; i++, faces++, face++) {
        if (SHARD.angle.pad < SHARD_FRAMES && SHARD.center.pad < frame) {
            work->center = SHARD.center;
            work->vertices[0] = *MODEL_VERTEX(pool, (u16)face->v0);
            work->vertices[0].vx -= work->center.vx;
            work->vertices[0].vy -= work->center.vy;
            work->vertices[0].vz -= work->center.vz;
            work->vertices[1] = *MODEL_VERTEX(pool, (u16)face->v1);
            work->vertices[1].vx -= work->center.vx;
            work->vertices[1].vy -= work->center.vy;
            work->vertices[1].vz -= work->center.vz;
            work->vertices[2] = *MODEL_VERTEX(pool, (u16)face->v2);
            work->vertices[2].vx -= work->center.vx;
            work->vertices[2].vy -= work->center.vy;
            work->vertices[2].vz -= work->center.vz;
            work->local.t[0] = work->center.vx;
            work->local.t[1] = work->center.vy;
            work->local.t[2] = work->center.vz;
            if (SHARD.center.pad < frame) {
                work->local.t[2] = SHARD.distance + work->local.t[2];
                if (!g_BattlePaused) {
                    SHARD.angle.vx += SHARD.spinX;
                    SHARD.angle.vz += SHARD.spinZ;
                    SHARD.distance += SHARD.speed;
                    SHARD.angle.pad++;
                }
            }
            MagicRotMatrix(&SHARD.angle, &work->local, &work->scale);
            gte_SetRotMatrix(&work->view);
            gte_ldclmv(&work->local.m[0][0]);
            gte_rtir();
            gte_stclmv(&work->local.m[0][0]);
            gte_ldclmv(&work->local.m[0][1]);
            gte_rtir();
            gte_stclmv(&work->local.m[0][1]);
            gte_ldclmv(&work->local.m[0][2]);
            gte_rtir();
            gte_stclmv(&work->local.m[0][2]);
            gte_SetTransMatrix(&work->view);
            gte_ldlv0(&work->local.t);
            gte_rt();
            gte_stlvl(&work->local.t);
            gte_SetRotMatrix(&work->local);
            gte_SetTransMatrix(&work->local);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            setPolyG3(prim);
            fade = g_MagicShardFade[SHARD.angle.pad];
            gte_nclip();
            gte_stopz(&work->opz);
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&work->otz);
            gte_ldrgb3(&face->rgb0, &face->rgb1, &face->rgb2);
            gte_lddp(fade);
            gte_dpct();
            gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
            setcode(prim, MODEL_G3_CODE | PRIM_TRANS);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->faces = faces;
    work->prim = prim;
    return face;
}

static s32 GetSine(s16 angle) {
    s32 sine;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            sine = g_MagicSines[angle];
        } else {
            sine = g_MagicSines[0x800 - angle];
        }
    } else {
        if (angle < 0xC00) {
            sine = -g_MagicSines[angle - 0x800];
        } else {
            sine = -g_MagicSines[0x1000 - angle];
        }
    }
    return sine;
}

static s32 GetCosine(s16 angle) {
    s32 cosine;

    angle &= 0xFFF;
    if (angle < 0x800) {
        if (angle < 0x400) {
            cosine = g_MagicSines[0x400 - angle];
        } else {
            cosine = -g_MagicSines[angle - 0x400];
        }
    } else {
        if (angle < 0xC00) {
            cosine = -g_MagicSines[0xC00 - angle];
        } else {
            cosine = g_MagicSines[angle - 0xC00];
        }
    }
    return cosine;
}

// The same as the RotMatrix of the SDK. The scale is not used.
void MagicRotMatrix(SVECTOR* angle, MATRIX* matrix, VECTOR* scale) {
    s32 cosX = GetCosine(angle->vx);
    s32 cosY = GetCosine(angle->vy);
    s32 cosZ = GetCosine(angle->vz);
    s32 sinX = GetSine(angle->vx);
    s32 sinY = GetSine(angle->vy);
    s32 sinZ = GetSine(angle->vz);
    s32 a = (cosZ * -sinY) >> 12;
    s32 b = (sinZ * -sinY) >> 12;

    matrix->m[0][0] = (cosZ * cosY) >> 12;
    matrix->m[1][0] = ((sinZ * cosX) >> 12) - ((a * sinX) >> 12);
    matrix->m[2][0] = ((sinZ * sinX) >> 12) + ((a * cosX) >> 12);
    matrix->m[0][1] = (-sinZ * cosY) >> 12;
    matrix->m[1][1] = ((cosZ * cosX) >> 12) + ((b * sinX) >> 12);
    matrix->m[2][1] = ((cosZ * sinX) >> 12) - ((b * cosX) >> 12);
    matrix->m[0][2] = sinY;
    matrix->m[1][2] = (-cosY * sinX) >> 12;
    matrix->m[2][2] = (cosY * cosX) >> 12;
}

void* MagicAddBarrier(ShardWork* work, s32 frame) {
    u8* pool = MODEL_POOL(work->model);
    s32* list = (s32*)(pool + *work->model);

    work->tpage = *list & 0xFFFF0000;
    work->faces = 0;
    SetSpadStack(SPAD_STACK);
    AddShards(work, pool, list + 2, frame);
    ResetSpadStack();
    return work->prim;
}
