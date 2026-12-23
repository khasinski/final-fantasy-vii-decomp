//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"
#include "spad_stack.h"
#include <psxsdk/inline_c.h>

typedef struct {
    u16 count;
    u16 tpage;
} MagicFaceList;

typedef struct {
    u16 vertices[3];
    u16 shade; // the upper byte: bits of the primitive's code
    u32 uv0;   // with the palette
    u16 uv1;
    u16 uv2;
} MagicTexturedTriangle;

typedef struct {
    u16 vertices[4];
    u32 uv0; // with the palette
    u16 uv1;
    u16 uv2;
    u16 uv3;
    u16 shade; // the upper byte: bits of the primitive's code
} MagicTexturedQuad;

typedef struct {
    u16 vertices[3];
    u16 pad;
    u32 colors[3];
} MagicShadedTriangle;

typedef struct {
    u16 vertices[4];
    u32 colors[4];
} MagicShadedQuad;

void* MagicAddTexturedTriangles(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    MagicTexturedTriangle* face = (MagicTexturedTriangle*)(list + 1);
    s32 i;
    POLY_FT3* prim = work->prim;
    s32 shift = 14 - work->otLen;
    s32 grey;
    s32 count = list->count;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
        work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
        work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setlen(prim, 7);
        *(u32*)&prim->u1 = face->uv1 | work->tpage;
        *(u32*)&prim->u0 = face->uv0;
        gte_nclip();
        *(u16*)&prim->u2 = face->uv2;
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&work->otz);
            grey = (u8)face->shade;
            work->grey = (grey << 16) | (grey << 8) | grey;
            gte_ldrgb(&work->grey);
            gte_lddp(depth);
            gte_dpcs();
            gte_strgb(&prim->r0);
            setcode(prim, (face->shade >> 8) | 0x24);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->prim = prim;
    return face;
}

void* MagicAddTexturedQuads(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    MagicTexturedQuad* face = (MagicTexturedQuad*)(list + 1);
    s32 i;
    POLY_FT4* prim = work->prim;
    s32 shift = 14 - work->otLen;
    s32 grey;
    s32 count = list->count;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
        work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
        work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
        work->vertices[3] = *(SVECTOR*)(vertices + face->vertices[3]);
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        setlen(prim, 9);
        *(u32*)&prim->u1 = face->uv1 | work->tpage;
        *(u32*)&prim->u0 = face->uv0;
        gte_nclip();
        *(u16*)&prim->u2 = face->uv2;
        *(u16*)&prim->u3 = face->uv3;
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_ldv0(&work->vertices[3]);
            gte_rtps();
            gte_stsxy(&prim->x3);
            gte_avsz4();
            gte_stotz(&work->otz);
            grey = (u8)face->shade;
            work->grey = (grey << 16) | (grey << 8) | grey;
            gte_ldrgb(&work->grey);
            gte_lddp(depth);
            gte_dpcs();
            gte_strgb(&prim->r0);
            setcode(prim, (face->shade >> 8) | 0x2c);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->prim = prim;
    return face;
}

void* MagicAddShadedTriangles(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    MagicShadedTriangle* face = (MagicShadedTriangle*)(list + 1);
    s32 i;
    POLY_G3* prim = work->prim;
    s32 shift = 14 - work->otLen;
    s32 count = *(s32*)list;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
        work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
        work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_avsz3();
            gte_stotz(&work->otz);
            gte_ldrgb3(&face->colors[0], &face->colors[1], &face->colors[2]);
            gte_lddp(depth);
            gte_dpct();
            gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
            setlen(prim, 6);
            setcode(prim, (face->colors[0] >> 24) | 0x30);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->prim = prim;
    return face;
}

void* MagicAddShadedQuads(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    MagicShadedQuad* face = (MagicShadedQuad*)(list + 1);
    s32 i;
    POLY_G4* prim = work->prim;
    s32 shift = 14 - work->otLen;
    s32 count = list->count;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
        work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
        work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
        work->vertices[3] = *(SVECTOR*)(vertices + face->vertices[3]);
        gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
        gte_rtpt();
        gte_nclip();
        gte_stopz(&work->opz);
        if (work->opz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_ldv0(&work->vertices[3]);
            gte_rtps();
            gte_stsxy(&prim->x3);
            gte_avsz4();
            gte_stotz(&work->otz);
            gte_ldrgb3(&face->colors[0], &face->colors[1], &face->colors[2]);
            gte_lddp(depth);
            gte_dpct();
            gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
            gte_ldrgb(&face->colors[3]);
            gte_lddp(depth);
            gte_dpcs();
            gte_strgb(&prim->r3);
            setlen(prim, 8);
            setcode(prim, (face->colors[0] >> 24) | 0x38);
            addPrim(&work->ot[work->otz >> shift], prim);
            prim++;
        }
    }
    work->prim = prim;
    return face;
}

void* MagicAddIce(MagicIceWork* work, s32 depth) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    MagicFaceList* list = (MagicFaceList*)(vertices + *model);

    work->tpage = *(s32*)list & 0xFFFF0000;
    SetSpadStack(SPAD_STACK);
    list = MagicAddTexturedTriangles(work, vertices, list, depth);
    list = MagicAddTexturedQuads(work, vertices, list, depth);
    list = MagicAddShadedTriangles(work, vertices, list, depth);
    MagicAddShadedQuads(work, vertices, list, depth);
    ResetSpadStack();
    return work->prim;
}
