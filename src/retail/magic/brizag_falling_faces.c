//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"
#include <psxsdk/inline_c.h>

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

void MagicRotateScale(s16* angles, MATRIX* matrix, VECTOR* scale);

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
        if (g_MagicShards[shard].age < age + 7) {
            work->center = g_MagicShards[shard].center;
            work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
            work->vertices[0].vx -= work->center.vx;
            work->vertices[0].vy -= work->center.vy;
            work->vertices[0].vz -= work->center.vz;
            work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
            work->vertices[1].vx -= work->center.vx;
            work->vertices[1].vy -= work->center.vy;
            work->vertices[1].vz -= work->center.vz;
            work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
            work->vertices[2].vx -= work->center.vx;
            work->vertices[2].vy -= work->center.vy;
            work->vertices[2].vz -= work->center.vz;
            work->matrix.t[0] = ((work->center.vx * scale) >> 12) + work->pos.vx;
            work->matrix.t[1] = ((work->center.vy * scale) >> 12) + work->pos.vy;
            work->matrix.t[2] = ((work->center.vz * scale) >> 12) + work->pos.vz;
            if (g_MagicShards[shard].center.pad < frame) {
                work->matrix.t[1] = g_MagicShards[shard].height + work->matrix.t[1];
                if (!g_BattlePaused) {
                    g_MagicShards[shard].angles[0] += g_MagicShards[shard].spinX;
                    g_MagicShards[shard].angles[2] += g_MagicShards[shard].spinZ;
                    g_MagicShards[shard].height += g_MagicShards[shard].gravity;
                    g_MagicShards[shard].age++;
                }
            }
            MagicRotateScale(g_MagicShards[shard].angles, &work->matrix, &work->scale);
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
            if (age >= g_MagicShards[shard].age) {
                fade = 0;
            } else {
                fade = (g_MagicShards[shard].age - age) * 585;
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
