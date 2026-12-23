//! PSYQ=3.3 CC1=2.6.3

#include "model_prims.h"
#include <psxsdk/inline_o.h>

// The variant of Odin's sky. Every gouraud face stands between two draw modes: it is
// subtracted from what is behind it, and what comes after it is added again.
#define MODE_ADD 0x20 // semi-transparency of the draw mode
#define MODE_SUBTRACT 0x40

// Without a depth cue the triangles never load desc->color into tint: they use the value
// left by the last depth-cued face, or whatever was on the stack. The other way round a
// face with a depth cue but without a far color loses the code of its prim.
static inline void* AddModelPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, ModelPrimPtr prim) {
    s32 flag;
    s32 opz;
    s32 otz;
    s16 tint;
    s32 grey;
    s32 i;
    s32 count;
    ModelFacePtr face;
    u8* pool;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    u16 tpage;
    DR_MODE* mode;
    ModelPrimPtr smooth; // the gouraud prims

    pool = MODEL_POOL(desc->model);
    face.list = (s16*)(pool + desc->model[0]);
    count = *face.list++;
    tpage = desc->tpage | (*(u16*)face.list++ & MODEL_TPAGE_MASK);

    // The vertices of the next face are looked up while the GTE is busy.
    v0 = MODEL_VERTEX(pool, face.ft3->v0);
    v1 = MODEL_VERTEX(pool, face.ft3->v1);
    v2 = MODEL_VERTEX(pool, face.ft3->v2);
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.ft3[1].v0);
        v1 = MODEL_VERTEX(pool, face.ft3[1].v1);
        v2 = MODEL_VERTEX(pool, face.ft3[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            if (desc->flags & MODEL_NO_CULL) {
                opz = 1;
            } else {
                gte_nclip();
                gte_stopz(&opz);
            }
            if (opz > 0) {
                gte_avsz3();
                prim.ft3->tag = 7 << 24;
                gte_stotz(&otz);
                addPrim(&ot[otz >> (14 - shift)], prim.next);
                gte_stsxy3(&prim.ft3->x0, &prim.ft3->x1, &prim.ft3->x2);
                PRIM_WORD(prim.ft3->u0) = face.ft3->uv0;
                PRIM_HALF(prim.ft3->u1) = face.ft3->uv1;
                PRIM_HALF(prim.ft3->u2) = face.ft3->uv2;
                prim.ft3->tpage = tpage;
                if (desc->flags & MODEL_DEPTH_CUE) {
                    tint = face.ft3->grey | (face.ft3->grey << 8);
                    if (desc->color) {
                        gte_ldrgb(&tint);
                        gte_lddp(desc->color);
                        gte_dpcs();
                        gte_strgb(&prim.ft3->r0);
                        prim.ft3->code = MODEL_FT3_CODE;
                    } else {
                        PRIM_WORD(prim.ft3->r0) = tint;
                    }
                } else {
                    PRIM_WORD(prim.ft3->r0) = MODEL_GREY(MODEL_FT3_CODE, tint);
                }
                if (desc->flags & MODEL_SEMI_TRANS) {
                    prim.ft3->code |= 2;
                }
                prim.ft3++;
            }
        }
        face.ft3++;
    }

    count = *face.list;
    face.list += 2;
    v0 = MODEL_VERTEX(pool, face.ft4->v0);
    v1 = MODEL_VERTEX(pool, face.ft4->v1);
    v2 = MODEL_VERTEX(pool, face.ft4->v2);
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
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
                gte_ldv0(MODEL_VERTEX(pool, face.ft4->v3));
                gte_rtps();
                gte_stsxy(&prim.ft4->x3);
                gte_avsz4();
                gte_stotz(&otz);
                prim.ft4->tag = 9 << 24;
                addPrim(&ot[otz >> (14 - shift)], prim.next);
                PRIM_WORD(prim.ft4->u0) = face.ft4->uv0;
                PRIM_HALF(prim.ft4->u1) = face.ft4->uv1;
                PRIM_HALF(prim.ft4->u2) = face.ft4->uv2;
                PRIM_HALF(prim.ft4->u3) = face.ft4->uv3;
                prim.ft4->tpage = tpage;
                if (desc->flags & MODEL_DEPTH_CUE) {
                    tint = face.ft4->grey;
                    tint = (tint << 8) | tint;
                    if (desc->color) {
                        gte_ldrgb(&tint);
                        gte_lddp(desc->color);
                        gte_dpcs();
                        gte_strgb(&prim.ft4->r0);
                        prim.ft4->code = MODEL_FT4_CODE;
                    } else {
                        PRIM_WORD(prim.ft4->r0) = tint;
                    }
                } else {
                    tint = grey = (u8)desc->color;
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

    count = *face.list;
    face.list += 2;
    smooth.next = prim.next;
    v0 = MODEL_VERTEX(pool, face.g3->v0);
    v1 = MODEL_VERTEX(pool, face.g3->v1);
    v2 = MODEL_VERTEX(pool, face.g3->v2);
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.g3[1].v0);
        v1 = MODEL_VERTEX(pool, face.g3[1].v1);
        v2 = MODEL_VERTEX(pool, face.g3[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            if (desc->flags & MODEL_NO_CULL) {
                opz = 1;
            } else {
                gte_nclip();
                gte_stopz(&opz);
            }
            if (opz >= 0) {
                gte_avsz3();
                smooth.g3->tag = 6 << 24;
                gte_stotz(&otz);
                gte_stsxy3(&smooth.g3->x0, &smooth.g3->x1, &smooth.g3->x2);
                if (desc->color) {
                    gte_ldrgb3(&face.g3->rgb0, &face.g3->rgb1, &face.g3->rgb2);
                    gte_lddp(desc->color);
                    gte_dpct();
                    gte_strgb3(&smooth.g3->r0, &smooth.g3->r1, &smooth.g3->r2);
                    smooth.g3->code = MODEL_G3_CODE;
                } else {
                    PRIM_WORD(smooth.g3->r0) = face.g3->rgb0;
                    PRIM_WORD(smooth.g3->r1) = face.g3->rgb1;
                    PRIM_WORD(smooth.g3->r2) = face.g3->rgb2;
                }
                if (desc->flags & MODEL_SEMI_TRANS) {
                    smooth.g3->code |= 2;
                }
                mode = (DR_MODE*)(smooth.g3 + 1);
                SetDrawMode(mode, 0, 1, MODE_ADD, NULL);
                AddPrim(&ot[otz >> (14 - shift)], mode);
                addPrim(&ot[otz >> (14 - shift)], smooth.next);
                mode++;
                SetDrawMode(mode, 0, 1, MODE_SUBTRACT, NULL);
                AddPrim(&ot[otz >> (14 - shift)], mode);
                smooth.next = mode + 1;
            }
        }
        face.g3++;
    }

    count = *face.list;
    face.list += 2;
    v0 = MODEL_VERTEX(pool, face.g4->v0);
    v1 = MODEL_VERTEX(pool, face.g4->v1);
    v2 = MODEL_VERTEX(pool, face.g4->v2);
    for (i = 0; i < count; i++) {
        gte_ldv3(v0, v1, v2);
        gte_rtpt();
        v0 = MODEL_VERTEX(pool, face.g4[1].v0);
        v1 = MODEL_VERTEX(pool, face.g4[1].v1);
        v2 = MODEL_VERTEX(pool, face.g4[1].v2);
        gte_stflg(&flag);
        if (!(flag & MODEL_CLIP_FLAGS)) {
            if (desc->flags & MODEL_NO_CULL) {
                opz = 1;
            } else {
                gte_nclip();
                gte_stopz(&opz);
            }
            if (opz >= 0) {
                gte_stsxy3(&smooth.g4->x0, &smooth.g4->x1, &smooth.g4->x2);
                gte_ldv0(MODEL_VERTEX(pool, face.g4->v3));
                gte_rtps();
                gte_stsxy(&smooth.g4->x3);
                gte_avsz4();
                gte_stotz(&otz);
                smooth.g4->tag = 8 << 24;
                if (desc->color) {
                    gte_ldrgb3(&face.g4->rgb0, &face.g4->rgb1, &face.g4->rgb2);
                    gte_lddp(desc->color);
                    gte_dpct();
                    gte_strgb3(&smooth.g4->r0, &smooth.g4->r1, &smooth.g4->r2);
                    gte_ldrgb(&face.g4->rgb3);
                    gte_lddp(desc->color);
                    gte_dpcs();
                    gte_strgb(&smooth.g4->r3);
                    smooth.g4->code = MODEL_G4_CODE;
                } else {
                    PRIM_WORD(smooth.g4->r0) = face.g4->rgb0;
                    PRIM_WORD(smooth.g4->r1) = face.g4->rgb1;
                    PRIM_WORD(smooth.g4->r2) = face.g4->rgb2;
                    PRIM_WORD(smooth.g4->r3) = face.g4->rgb3;
                }
                if (desc->flags & MODEL_SEMI_TRANS) {
                    smooth.g4->code |= 2;
                }
                mode = (DR_MODE*)(smooth.g4 + 1);
                SetDrawMode(mode, 0, 1, MODE_ADD, NULL);
                AddPrim(&ot[otz >> (14 - shift)], mode);
                addPrim(&ot[otz >> (14 - shift)], smooth.next);
                mode++;
                SetDrawMode(mode, 0, 1, MODE_SUBTRACT, NULL);
                AddPrim(&ot[otz >> (14 - shift)], mode);
                smooth.next = mode + 1;
            }
        }
        face.g4++;
    }
    return smooth.next;
}

void* MagicAddSkyPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer) {
    ModelPrimPtr prim;

    prim.next = buffer;
    return AddModelPrims(desc, ot, shift, prim);
}
