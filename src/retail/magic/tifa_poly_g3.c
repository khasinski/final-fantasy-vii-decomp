//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"
#include "model_prims.h"
#include "spad_stack.h"
#include "effect_prims.h"
#include <psxsdk/inline_c.h>

typedef struct {
    u16 v0;
    u16 v1;
    u16 v2;
    u16 pad06;
    u32 c0;
    u32 c1;
    u32 c2;
} TifaG3Face;

typedef struct {
    s32 count;
    TifaG3Face faces[1];
} TifaG3List;

void* MagicAddG3ModelPrims(TifaDrawCtx* ctx, u8* vertices, TifaG3List* list, s32 depthCue) {
    POLY_G3* prim = ctx->prim;
    TifaG3Face* face = list->faces;
    s32 count = list->count;
    s32 shift = 14 - ctx->otShift;
    s32 i;

    for (i = 0; i < count; i++, face++) {
        gte_ldv3(vertices + face->v0, vertices + face->v1, vertices + face->v2);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&ctx->opz);
        if (ctx->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&ctx->otz);
            gte_ldrgb3(&face->c0, &face->c1, &face->c2);
            gte_lddp(depthCue);
            gte_dpct();
            gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
            setlen(prim, 6);
            if (depthCue != 0) {
                setcode(prim, MODEL_G3_CODE | PRIM_TRANS);
            } else {
                setcode(prim, MODEL_G3_CODE);
            }
            addPrim(&ctx->ot[ctx->otz >> shift], prim);
            prim++;
        }
    }
    ctx->prim = prim;
    return face;
}

void* MagicDrawG3Model(TifaDrawCtx* ctx, s32 depthCue) {
    s32* section = (s32*)(MODEL_POOL(ctx->model) + ctx->model[0]);
    u8* verts;

    ctx->tpageFlags = section[0] & 0xFFFF0000;
    verts = (u8*)ctx->vertices; // the offsets in the faces count bytes
    SetSpadStack(SPAD_STACK);
    MagicAddG3ModelPrims(ctx, verts, (TifaG3List*)(section + 2), depthCue);
    ResetSpadStack();
    return ctx->prim;
}
