//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include "model_prims.h"
#include "spad_stack.h"
#include <psxsdk/inline_c.h>

void MagicRotateScale(s16* angles, MATRIX* matrix, VECTOR* scale);

extern s16 g_MagicSines[1025]; // a quarter of the circle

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
        vertex = MODEL_VERTEX(vertices, face->vertices[0]);
        x = vertex->vx;
        y = vertex->vy;
        z = vertex->vz;
        vertex = MODEL_VERTEX(vertices, face->vertices[1]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        vertex = MODEL_VERTEX(vertices, face->vertices[2]);
        x += vertex->vx;
        y += vertex->vy;
        z += vertex->vz;
        x /= 3;
        y /= 3;
        z /= 3;
        g_MagicShards[shard].falling.center.vx = x;
        g_MagicShards[shard].falling.center.vy = y;
        g_MagicShards[shard].falling.center.vz = z;
        y += 2200;
        y = (y * y) / rate;
        g_MagicShards[shard].falling.center.pad = y;
        g_MagicShards[shard].falling.angles[0] = g_MagicShards[shard].falling.angles[1] =
            g_MagicShards[shard].falling.angles[2] = g_MagicShards[shard].falling.age = 0;
        random = rand();
        if (random & 0x800) {
            g_MagicShards[shard].falling.spinX = (random & 7) * 12;
        } else {
            g_MagicShards[shard].falling.spinX = -((random & 7) * 12);
        }
        g_MagicShards[shard].falling.height = 0;
        if (random & 0x204080) {
            g_MagicShards[shard].falling.spinZ = ((random >> 3) & 7) * 12;
        } else {
            g_MagicShards[shard].falling.spinZ = -(((random >> 3) & 7) * 12);
        }
        g_MagicShards[shard].falling.gravity = -((y + lag) * ((random & 3) + 2));
        shard++;
        face++;
    }
    work->shard = shard;
    return face;
}

void MagicInitFalling(MagicIceWork* work) {
    s32* model = work->model;
    u8* vertices = MODEL_POOL(model);
    s32* list = (s32*)(vertices + *model);

    work->shard = 0;
    SetSpadStack(SPAD_STACK);
    MagicInitFallingFaces(work, vertices, list + 2);
    ResetSpadStack();
}

// Each turns around its own centre.
void* MagicAddFallingFaces(MagicIceWork* work, u8* vertices, s32* list, s32 frame) {
    MagicIceFace* face = (MagicIceFace*)(list + 1);
    s32 i = 0;
    s32 shard = work->shard;
    POLY_G3* prim = work->prim;
    s32 shift = 14 - work->otLen;
    s32 count = *list;
    s32 scale = work->scale.vx;
    s32 age = work->age;
    s32 fade;

    for (; i < count; i++, shard++, face++) {
        if (g_MagicShards[shard].falling.age < age + 7) {
            work->center = g_MagicShards[shard].falling.center;
            work->vertices[0] = *MODEL_VERTEX(vertices, face->vertices[0]);
            work->vertices[0].vx -= work->center.vx;
            work->vertices[0].vy -= work->center.vy;
            work->vertices[0].vz -= work->center.vz;
            work->vertices[1] = *MODEL_VERTEX(vertices, face->vertices[1]);
            work->vertices[1].vx -= work->center.vx;
            work->vertices[1].vy -= work->center.vy;
            work->vertices[1].vz -= work->center.vz;
            work->vertices[2] = *MODEL_VERTEX(vertices, face->vertices[2]);
            work->vertices[2].vx -= work->center.vx;
            work->vertices[2].vy -= work->center.vy;
            work->vertices[2].vz -= work->center.vz;
            work->matrix.t[0] = ((work->center.vx * scale) >> 12) + work->pos.vx;
            work->matrix.t[1] = ((work->center.vy * scale) >> 12) + work->pos.vy;
            work->matrix.t[2] = ((work->center.vz * scale) >> 12) + work->pos.vz;
            if (g_MagicShards[shard].falling.center.pad < frame) {
                work->matrix.t[1] = g_MagicShards[shard].falling.height + work->matrix.t[1];
                if (!g_BattlePaused) {
                    g_MagicShards[shard].falling.angles[0] += g_MagicShards[shard].falling.spinX;
                    g_MagicShards[shard].falling.angles[2] += g_MagicShards[shard].falling.spinZ;
                    g_MagicShards[shard].falling.height += g_MagicShards[shard].falling.gravity;
                    g_MagicShards[shard].falling.age++;
                }
            }
            MagicRotateScale(g_MagicShards[shard].falling.angles, &work->matrix, &work->scale);
            gte_SetRotMatrix(&work->view);
            gte_ldclmv(&work->matrix.m[0][0]);
            gte_rtir();
            gte_stclmv(&work->matrix.m[0][0]);
            gte_ldclmv(&work->matrix.m[0][1]);
            gte_rtir();
            gte_stclmv(&work->matrix.m[0][1]);
            gte_ldclmv(&work->matrix.m[0][2]);
            gte_rtir();
            gte_stclmv(&work->matrix.m[0][2]);
            gte_SetTransMatrix(&work->view);
            gte_ldlv0(&work->matrix.t);
            gte_rt();
            gte_stlvl(&work->matrix.t);
            gte_SetRotMatrix(&work->matrix);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            setPolyG3(prim);
            if (age >= g_MagicShards[shard].falling.age) {
                fade = 0;
            } else {
                fade = (g_MagicShards[shard].falling.age - age) * 585;
            }
            gte_nclip();
            gte_stopz(&work->opz);
            if (work->opz > 0) {
                gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                gte_avsz3();
                gte_stotz(&work->otz);
                gte_ldrgb3(&face->colors[0], &face->colors[1], &face->colors[2]);
                gte_lddp(fade);
                gte_dpct();
                gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
                setcode(prim, 0x32);
                addPrim(&work->ot[work->otz >> shift], prim);
                prim++;
            }
        }
    }
    work->shard = shard;
    work->prim = prim;
    return face;
}

s32 MagicSine(s16 angle) {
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

s32 MagicCosine(s16 angle) {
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

// Rotation around the three axes, then a scale for each column.
void MagicRotateScale(s16* angles, MATRIX* matrix, VECTOR* scale) {
    s32 cosX = MagicCosine(angles[0]);
    s32 cosY = MagicCosine(angles[1]);
    s32 cosZ = MagicCosine(angles[2]);
    s32 sinX = MagicSine(angles[0]);
    s32 sinY = MagicSine(angles[1]);
    s32 sinZ = MagicSine(angles[2]);
    s32 m00 = (((cosZ * cosY) >> 12) * scale->vx) >> 12;
    s32 m10 = ((((sinZ * cosX) >> 12) - ((((cosZ * -sinY) >> 12) * sinX) >> 12)) * scale->vx) >> 12;
    s32 m20 = ((((sinZ * sinX) >> 12) + ((((cosZ * -sinY) >> 12) * cosX) >> 12)) * scale->vx) >> 12;
    s32 m01 = (((-sinZ * cosY) >> 12) * scale->vy) >> 12;
    s32 m11 = ((((cosZ * cosX) >> 12) + ((((sinZ * -sinY) >> 12) * sinX) >> 12)) * scale->vy) >> 12;
    s32 m21 = ((((cosZ * sinX) >> 12) - ((((sinZ * -sinY) >> 12) * cosX) >> 12)) * scale->vy) >> 12;
    s32 m02 = (sinY * scale->vz) >> 12;
    s32 m12 = (((-cosY * sinX) >> 12) * scale->vz) >> 12;
    s32 m22 = (((cosY * cosX) >> 12) * scale->vz) >> 12;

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

void* MagicAddFalling(MagicIceWork* work, s32 frame) {
    s32* model = work->model;
    u8* vertices = MODEL_POOL(model);
    s32* list = (s32*)(vertices + *model);

    work->tpage = *list & 0xFFFF0000;
    work->shard = 0;
    SetSpadStack(SPAD_STACK);
    MagicAddFallingFaces(work, vertices, list + 2, frame);
    ResetSpadStack();
    return work->prim;
}
