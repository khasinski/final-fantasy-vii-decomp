//! PSYQ=3.3 CC1=2.6.3

#include "model_prims.h"
#include <psxsdk/inline_c.h>
#include <psxsdk/gtemac.h>

// Work area in the scratchpad.
typedef struct {
    SVECTOR v[4]; // corners of the face relative to its centre
    SVECTOR centre;
} ScatterWork;

#define SCATTER_WORK ((ScatterWork*)0x1F800300)
#define SCATTER_TRANSFORM ((MATRIX*)0x1F800328)

// The first Japanese release takes a table of pointers to the buckets.
#ifdef RETAIL_JP
typedef u_long* ScatterBucket;
#define SCATTER_BUCKET(ot, z) ((ot)[z])
#else
typedef u_long ScatterBucket;
#define SCATTER_BUCKET(ot, z) (&(ot)[z])
#endif

// Draws a model whose triangles fly apart: every face has its own offset and spins
// around its centre by the rotation in local. Only the two triangle lists are drawn,
// from both sides. The textured quad list is skipped, so it has to be empty.
static inline void* AddScatteredPrims(ModelRenderDesc* desc, ScatterBucket* ot, s32 shift, ModelPrimPtr prim, SVECTOR* offset,
                                      MATRIX* view, MATRIX* local) {
    s32 flag;
    s32 otz;
    s32 i;
    s32 count;
    ModelFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u16 tpage;
    ScatterWork* work = SCATTER_WORK;
    MATRIX* transform = SCATTER_TRANSFORM;

    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*(u16*)face.list++ & MODEL_TPAGE_MASK);

    v0 = MODEL_VERTEX(pool, face.ft3->v0);
    v1 = MODEL_VERTEX(pool, face.ft3->v1);
    v2 = MODEL_VERTEX(pool, face.ft3->v2);
    for (i = 0; i < count; i++) {
        // Move the face to its own offset, turned by local around its centre.
        work->centre.vx = (v0->vx + v1->vx + v2->vx) / 3;
        work->centre.vy = (v0->vy + v1->vy + v2->vy) / 3;
        work->centre.vz = (v0->vz + v1->vz + v2->vz) / 3;
        work->v[0].vx = v0->vx - work->centre.vx;
        work->v[0].vy = v0->vy - work->centre.vy;
        work->v[0].vz = v0->vz - work->centre.vz;
        work->v[1].vx = v1->vx - work->centre.vx;
        work->v[1].vy = v1->vy - work->centre.vy;
        work->v[1].vz = v1->vz - work->centre.vz;
        work->v[2].vx = v2->vx - work->centre.vx;
        work->v[2].vy = v2->vy - work->centre.vy;
        work->v[2].vz = v2->vz - work->centre.vz;
        local->t[0] = work->centre.vx + offset->vx;
        local->t[1] = work->centre.vy + offset->vy;
        local->t[2] = work->centre.vz + offset->vz;
        offset++;
        gte_CompMatrix(view, local, transform);
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.ft3[1].v0);
        v1 = MODEL_VERTEX(pool, face.ft3[1].v1);
        v2 = MODEL_VERTEX(pool, face.ft3[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            s16 code;

            gte_avsz3();
            prim.ft3->tag = 7 << 24;
            gte_stotz(&otz);
            addPrim(SCATTER_BUCKET(ot, otz >> (14 - shift)), prim.next);
            gte_stsxy3(&prim.ft3->x0, &prim.ft3->x1, &prim.ft3->x2);
            PRIM_WORD(prim.ft3->u0) = face.ft3->uv0;
            PRIM_HALF(prim.ft3->u1) = face.ft3->uv1;
            PRIM_HALF(prim.ft3->u2) = face.ft3->uv2;
            prim.ft3->tpage = tpage;
            if (desc->flags & MODEL_DEPTH_CUE) {
                s16 grey = face.ft3->grey;
                PRIM_WORD(prim.ft3->r0) = MODEL_GREY(MODEL_FT3_CODE, grey);
            } else {
                s16 grey = desc->color;
                PRIM_WORD(prim.ft3->r0) = MODEL_GREY(MODEL_FT3_CODE, grey);
            }
            code = prim.ft3->code;
            prim.ft3->code = desc->flags & MODEL_SEMI_TRANS ? code | 2 : code;
            prim.ft3++;
        }
        face.ft3++;
    }

    face.list += 2; // skip the textured quads
    count = *face.list;
    face.list += 2;
    v0 = MODEL_VERTEX(pool, face.g3->v0);
    v1 = MODEL_VERTEX(pool, face.g3->v1);
    v2 = MODEL_VERTEX(pool, face.g3->v2);
    for (i = 0; i < count; i++) {
        // Move the face to its own offset, turned by local around its centre.
        work->centre.vx = (v0->vx + v1->vx + v2->vx) / 3;
        work->centre.vy = (v0->vy + v1->vy + v2->vy) / 3;
        work->centre.vz = (v0->vz + v1->vz + v2->vz) / 3;
        work->v[0].vx = v0->vx - work->centre.vx;
        work->v[0].vy = v0->vy - work->centre.vy;
        work->v[0].vz = v0->vz - work->centre.vz;
        work->v[1].vx = v1->vx - work->centre.vx;
        work->v[1].vy = v1->vy - work->centre.vy;
        work->v[1].vz = v1->vz - work->centre.vz;
        work->v[2].vx = v2->vx - work->centre.vx;
        work->v[2].vy = v2->vy - work->centre.vy;
        work->v[2].vz = v2->vz - work->centre.vz;
        local->t[0] = work->centre.vx + offset->vx;
        local->t[1] = work->centre.vy + offset->vy;
        local->t[2] = work->centre.vz + offset->vz;
        offset++;
        gte_CompMatrix(view, local, transform);
        gte_SetRotMatrix(transform);
        gte_SetTransMatrix(transform);
        gte_ldv3(&work->v[0], &work->v[1], &work->v[2]);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.g3[1].v0);
        v1 = MODEL_VERTEX(pool, face.g3[1].v1);
        v2 = MODEL_VERTEX(pool, face.g3[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            gte_avsz3();
            prim.g3->tag = 6 << 24;
            gte_stotz(&otz);
            addPrim(SCATTER_BUCKET(ot, otz >> (14 - shift)), prim.next);
            gte_stsxy3(&prim.g3->x0, &prim.g3->x1, &prim.g3->x2);
            gte_ldrgb3(&face.g3->rgb0, &face.g3->rgb1, &face.g3->rgb2);
            gte_lddp(desc->color);
            gte_dpct();
            gte_strgb3(&prim.g3->r0, &prim.g3->r1, &prim.g3->r2);
            prim.g3->code = desc->flags & MODEL_SEMI_TRANS ? MODEL_G3_CODE | 2 : MODEL_G3_CODE;
            prim.g3++;
        }
        face.g3++;
    }
    return prim.next;
}

void* MagicAddScatteredPrims(ModelRenderDesc* desc, ScatterBucket* ot, s32 shift, void* buffer, SVECTOR* offset, MATRIX* view,
                             MATRIX* local) {
    ModelPrimPtr prim;

    prim.next = buffer;
    return AddScatteredPrims(desc, ot, shift, prim, offset, view, local);
}
