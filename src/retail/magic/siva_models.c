//! PSYQ=3.6 CC1=2.6.3
#include "siva.h"
#include "model_prims.h"
#include "effect_prims.h"
#include <psxsdk/inline_o.h>

// The faces of the engine's models. They address vertices by byte offset into the pool.
typedef struct {
    s16 v0, v1, v2;
    u16 tpage;
    u32 color; // with the GPU code
    u32 uv0;   // with the clut
    u16 uv1;
    u16 uv2;
} IceTriangle;

typedef struct {
    s16 v0, v1, v2, v3;
    u32 color;
    u32 uv0;
    u16 uv1;
    u16 uv2;
    u16 uv3;
    u16 tpage;
} IceQuad;

typedef union {
    s16* list; // the number of faces, before them
    IceTriangle* triangle;
    IceQuad* quad;
} IceFacePtr;

#define VERTEX(offset) MODEL_VERTEX(pool, offset)

// The corners of a shard around its middle.
typedef struct {
    SVECTOR corners[4];
    SVECTOR middle;
} ShardWork;

extern ShardWork* g_MagicShardWork; // in the scratchpad

// Draws a block of ice, without the faces that look away. Like MagicAddShards, it links the primitives behind the
// entry that the wanted one points to.
void* MagicAddIce(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim) {
    s32 flag;
    s32 opz;
    s32 otz;
    s32* model = desc->model;
    u8* pool = MODEL_POOL(model);
    IceFacePtr face;
    POLY_FT3* ft3 = prim;
    POLY_FT4* ft4;
    SVECTOR *v0, *v1, *v2;
    s32 count;
    s32 i;

    face.list = (s16*)(pool + *model);
    count = *face.list;
    face.list += 2;
    v0 = VERTEX(face.triangle->v0);
    v1 = VERTEX(face.triangle->v1);
    v2 = VERTEX(face.triangle->v2);
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = VERTEX(face.triangle[1].v0);
        v1 = VERTEX(face.triangle[1].v1);
        v2 = VERTEX(face.triangle[1].v2);
        gte_stflg(&flag);
        gte_nclip();
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_stopz(&opz);
            if (opz > 0) {
                gte_avsz3();
                ft3->tag = PRIM_LENGTH(7);
                gte_stotz(&otz);
                addPrim(ot[otz >> (14 - otLen)], ft3);
                gte_stsxy3(&ft3->x0, &ft3->x1, &ft3->x2);
                ft3->tpage = face.triangle->tpage;
                *(u32*)&ft3->r0 = face.triangle->color;
                *(u32*)&ft3->u0 = face.triangle->uv0;
                *(u16*)&ft3->u1 = face.triangle->uv1;
                *(u16*)&ft3->u2 = face.triangle->uv2;
                ft3++;
            }
        }
        face.triangle++;
    }
    count = *face.list;
    face.list += 2;
    v0 = VERTEX(face.quad->v0);
    v1 = VERTEX(face.quad->v1);
    v2 = VERTEX(face.quad->v2);
    ft4 = (POLY_FT4*)ft3;
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = VERTEX(face.quad[1].v0);
        v1 = VERTEX(face.quad[1].v1);
        v2 = VERTEX(face.quad[1].v2);
        gte_stflg(&flag);
        gte_nclip();
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_stopz(&opz);
            if (opz >= 0) {
                gte_stsxy3(&ft4->x0, &ft4->x1, &ft4->x2);
                gte_ldv0(VERTEX(face.quad->v3));
                gte_rtps();
                gte_stsxy(&ft4->x3);
                gte_avsz4();
                gte_stotz(&otz);
                ft4->tag = PRIM_LENGTH(9);
                addPrim(ot[otz >> (14 - otLen)], ft4);
                *(u32*)&ft4->r0 = face.quad->color;
                *(u32*)&ft4->u0 = face.quad->uv0;
                *(u16*)&ft4->u1 = face.quad->uv1;
                *(u16*)&ft4->u2 = face.quad->uv2;
                *(u16*)&ft4->u3 = face.quad->uv3;
                ft4->tpage = face.quad->tpage;
                ft4++;
            }
        }
        face.quad++;
    }
    return ft4;
}

// Draws the triangles of a block of ice, each with a matrix of its own.
void* MagicAddShards(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim, MATRIX* matrix) {
    s32 flag;
    s32 otz;
    s32* model = desc->model;
    u8* pool = MODEL_POOL(model);
    IceFacePtr face;
    POLY_FT3* poly = prim;
    SVECTOR *v0, *v1, *v2;
    s32 count;
    s32 i;

    face.list = (s16*)(pool + *model);
    count = *face.list;
    face.list += 2;
    v0 = VERTEX(face.triangle->v0);
    v1 = VERTEX(face.triangle->v1);
    v2 = VERTEX(face.triangle->v2);
    for (i = 0; i < count; i++) {
        g_MagicShardWork->middle.vx = (v0->vx + v1->vx + v2->vx) / 3;
        g_MagicShardWork->middle.vy = (v0->vy + v1->vy + v2->vy) / 3;
        g_MagicShardWork->middle.vz = (v0->vz + v1->vz + v2->vz) / 3;
        g_MagicShardWork->corners[0].vx = v0->vx - g_MagicShardWork->middle.vx;
        g_MagicShardWork->corners[0].vy = v0->vy - g_MagicShardWork->middle.vy;
        g_MagicShardWork->corners[0].vz = v0->vz - g_MagicShardWork->middle.vz;
        g_MagicShardWork->corners[1].vx = v1->vx - g_MagicShardWork->middle.vx;
        g_MagicShardWork->corners[1].vy = v1->vy - g_MagicShardWork->middle.vy;
        g_MagicShardWork->corners[1].vz = v1->vz - g_MagicShardWork->middle.vz;
        g_MagicShardWork->corners[2].vx = v2->vx - g_MagicShardWork->middle.vx;
        g_MagicShardWork->corners[2].vy = v2->vy - g_MagicShardWork->middle.vy;
        g_MagicShardWork->corners[2].vz = v2->vz - g_MagicShardWork->middle.vz;
        gte_SetRotMatrix(matrix);
        gte_SetTransMatrix(matrix);
        matrix++;
        gte_ldv3(&g_MagicShardWork->corners[0], &g_MagicShardWork->corners[1], &g_MagicShardWork->corners[2]);
        gte_rtpt();
        v0 = VERTEX(face.triangle[1].v0);
        v1 = VERTEX(face.triangle[1].v1);
        v2 = VERTEX(face.triangle[1].v2);
        gte_stflg(&flag);
        if (!(flag & GTE_CLIP_FLAGS)) {
            gte_avsz3();
            poly->tag = PRIM_LENGTH(7);
            gte_stotz(&otz);
            addPrim(ot[otz >> (14 - otLen)], poly);
            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
            poly->tpage = face.triangle->tpage | BLEND_ADD;
            gte_ldrgb(&face.triangle->color);
            gte_lddp(desc->color);
            gte_dpcs();
            gte_strgb(&poly->r0);
            poly->code = MODEL_FT3_CODE | PRIM_TRANS;
            *(u32*)&poly->u0 = face.triangle->uv0;
            *(u16*)&poly->u1 = face.triangle->uv1;
            *(u16*)&poly->u2 = face.triangle->uv2;
            poly++;
        }
        face.triangle++;
    }
    return poly;
}
