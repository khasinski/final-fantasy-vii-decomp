//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"
#include "model_prims.h"
#include <psxsdk/inline_o.h>

#define FLIP_V(poly, field) (poly)->field = ~((poly)->field + 2)

// Corners of the current face, in the scratchpad.
extern SVECTOR* g_MagicScrollCorners;

static inline void ScrollCorner(SVECTOR* out, SVECTOR* in, s32 offset) {
    out->vx = in->vx;
    out->vy = in->vy + offset;
    out->vz = in->vz;
}

// Adds the textured quads of a model that is moved up or down, in front of the scene or behind it. With flip the
// texture is upside down.
static inline void* AddScrolledModel(ModelRenderDesc* desc, ModelPrimPtr prim, s32 offset, s32 flip) {
    s32 flag;
    s32 opz;
    u32 grey;
    u16 tpage;
    s32 i;
    s32 count;
    ModelFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u_long* ot;

    pool = (u8*)(desc->model + 1);
    face.list = (s16*)(pool + desc->model[0]);
    face.list++; // no triangles
    tpage = desc->tpage | (*(u16*)face.list++ & MODEL_TPAGE_MASK);
    count = *face.list;
    face.list += 2;
    v0 = MODEL_VERTEX(pool, face.ft4->v0);
    v1 = MODEL_VERTEX(pool, face.ft4->v1);
    v2 = MODEL_VERTEX(pool, face.ft4->v2);
    for (i = 0; i < count; i++) {
        ScrollCorner(&g_MagicScrollCorners[0], v0, offset);
        ScrollCorner(&g_MagicScrollCorners[1], v1, offset);
        ScrollCorner(&g_MagicScrollCorners[2], v2, offset);
        gte_ldv3(&g_MagicScrollCorners[0], &g_MagicScrollCorners[1], &g_MagicScrollCorners[2]);
        gte_rtpt();
        if (g_MagicScrollCorners[0].vy > 0 || g_MagicScrollCorners[1].vy > 0 || g_MagicScrollCorners[2].vy > 0) {
            ot = &g_cDb->otShadow;
        } else {
            ot = &g_cDb->otFront[1];
        }
        v0 = MODEL_VERTEX(pool, face.ft4[1].v0);
        v1 = MODEL_VERTEX(pool, face.ft4[1].v1);
        v2 = MODEL_VERTEX(pool, face.ft4[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            if (desc->flags & MODEL_NO_CULL) {
                opz = 1;
            } else {
                gte_nclip();
                gte_stopz(&opz);
            }
            if (opz >= 0) {
                gte_stsxy3(&prim.ft4->x0, &prim.ft4->x1, &prim.ft4->x2);
                g_MagicScrollCorners[3].vx = MODEL_VERTEX(pool, face.ft4->v3)->vx;
                g_MagicScrollCorners[3].vy = MODEL_VERTEX(pool, face.ft4->v3)->vy + offset;
                g_MagicScrollCorners[3].vz = MODEL_VERTEX(pool, face.ft4->v3)->vz;
                gte_ldv0(&g_MagicScrollCorners[3]);
                gte_rtps();
                gte_stsxy(&prim.ft4->x3);
                prim.ft4->tag = 9 << 24;
                addPrim(ot, prim.next);
                PRIM_WORD(prim.ft4->u0) = face.ft4->uv0;
                PRIM_HALF(prim.ft4->u1) = face.ft4->uv1;
                PRIM_HALF(prim.ft4->u2) = face.ft4->uv2;
                PRIM_HALF(prim.ft4->u3) = face.ft4->uv3;
                if (flip) {
                    FLIP_V(prim.ft4, v0);
                    FLIP_V(prim.ft4, v1);
                    FLIP_V(prim.ft4, v2);
                    FLIP_V(prim.ft4, v3);
                }
                prim.ft4->tpage = tpage;
                if (desc->flags & MODEL_DEPTH_CUE) {
                    grey = face.ft4->grey;
                    grey = MODEL_GREY(MODEL_FT4_CODE, grey);
                    if (desc->color != 0) {
                        gte_ldrgb(&grey);
                        gte_lddp(desc->color);
                        gte_dpcs();
                        gte_strgb(&prim.ft4->r0);
                        prim.ft4->code = MODEL_FT4_CODE;
                    } else {
                        PRIM_WORD(prim.ft4->r0) = grey;
                    }
                } else {
                    grey = (u8)desc->color;
                    PRIM_WORD(prim.ft4->r0) = MODEL_GREY(MODEL_FT4_CODE, grey);
                }
                if (desc->flags & MODEL_SEMI_TRANS) {
                    prim.ft4->code |= 2;
                }
                prim.ft4++;
            }
        }
        face.ft4++;
    }
    return prim.next;
}

void* MagicAddScrolledModel(ModelRenderDesc* desc, u_long* unused, s32 shift, ModelPrimPtr prim, s32 offset, s32 flip) {
    return AddScrolledModel(desc, prim, offset, flip);
}
