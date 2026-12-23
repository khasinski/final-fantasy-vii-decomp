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

// A face that comes too close is not drawn any more.
void* MagicAddTexturedTriangleShards(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    s32 count = list->count;
    s32 shift = 14 - work->otLen;
    MagicTexturedTriangle* face = (MagicTexturedTriangle*)(list + 1);
    MagicShard* shard = work->shards;
    s32 i;
    POLY_FT3* prim = work->prim;

    for (i = 0; i < count; i++, face++, shard++) {
        if (!shard->done) {
            work->origin = shard->center;
            work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
            work->vertices[0].vx -= work->origin.vx;
            work->vertices[0].vy -= work->origin.vy;
            work->vertices[0].vz -= work->origin.vz;
            work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
            work->vertices[1].vx -= work->origin.vx;
            work->vertices[1].vy -= work->origin.vy;
            work->vertices[1].vz -= work->origin.vz;
            work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
            work->vertices[2].vx -= work->origin.vx;
            work->vertices[2].vy -= work->origin.vy;
            work->vertices[2].vz -= work->origin.vz;
            work->matrix.t[0] = work->origin.vx + shard->offset.vx;
            work->matrix.t[1] = work->origin.vy + shard->offset.vy;
            work->matrix.t[2] = work->origin.vz + shard->offset.vz;
            if (!g_BattlePaused) {
                shard->angles[0] += shard->spin.vx;
                shard->angles[2] += shard->spin.vz;
                shard->offset.vx += shard->velocity[0];
                shard->offset.vy += shard->velocity[1];
                shard->offset.vz += shard->velocity[2];
                shard->velocity[1] += shard->gravity;
                shard->gravity += shard->gravity >> 4;
            }
            RotMatrix((SVECTOR*)shard->angles, &work->matrix);
            CompMatrix(&work->view, &work->matrix, &work->matrix);
            gte_SetRotMatrix(&work->matrix);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            setlen(prim, 7);
            *(u32*)&prim->r0 = 0x26686868; // with the code
            *(u32*)&prim->u1 = face->uv1 | work->tpage;
            *(u32*)&prim->u0 = face->uv0;
            gte_stflg(&work->flag);
            if (work->flag & 0x60000) {
                shard->done = 1;
            } else {
                gte_nclip();
                *(u16*)&prim->u2 = face->uv2;
                gte_stopz(&work->opz);
                if (work->opz != 0) {
                    gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                    gte_avsz3();
                    gte_stotz(&work->otz);
                    addPrim(&work->ot[work->otz >> shift], prim);
                    prim++;
                }
            }
        }
    }
    work->shards = shard;
    work->prim = prim;
    return face;
}

void* MagicAddTexturedQuadShards(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    s32 count = *(s32*)list;
    s32 shift = 14 - work->otLen;
    MagicTexturedQuad* face = (MagicTexturedQuad*)(list + 1);
    MagicShard* shard = work->shards;
    s32 i;
    POLY_FT4* prim = work->prim;

    for (i = 0; i < count; i++, face++, shard++) {
        if (!shard->done) {
            work->origin = shard->center;
            work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
            work->vertices[0].vx -= work->origin.vx;
            work->vertices[0].vy -= work->origin.vy;
            work->vertices[0].vz -= work->origin.vz;
            work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
            work->vertices[1].vx -= work->origin.vx;
            work->vertices[1].vy -= work->origin.vy;
            work->vertices[1].vz -= work->origin.vz;
            work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
            work->vertices[2].vx -= work->origin.vx;
            work->vertices[2].vy -= work->origin.vy;
            work->vertices[2].vz -= work->origin.vz;
            work->vertices[3] = *(SVECTOR*)(vertices + face->vertices[3]);
            work->vertices[3].vx -= work->origin.vx;
            work->vertices[3].vy -= work->origin.vy;
            work->vertices[3].vz -= work->origin.vz;
            work->matrix.t[0] = work->origin.vx + shard->offset.vx;
            work->matrix.t[1] = work->origin.vy + shard->offset.vy;
            work->matrix.t[2] = work->origin.vz + shard->offset.vz;
            if (!g_BattlePaused) {
                shard->angles[0] += shard->spin.vx;
                shard->angles[2] += shard->spin.vz;
                shard->offset.vx += shard->velocity[0];
                shard->offset.vy += shard->velocity[1];
                shard->offset.vz += shard->velocity[2];
                shard->velocity[1] += shard->gravity;
                shard->gravity += shard->gravity >> 4;
            }
            RotMatrix((SVECTOR*)shard->angles, &work->matrix);
            CompMatrix(&work->view, &work->matrix, &work->matrix);
            gte_SetRotMatrix(&work->matrix);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            setlen(prim, 9);
            *(u32*)&prim->r0 = 0x2E686868; // with the code
            *(u32*)&prim->u1 = face->uv1 | work->tpage;
            *(u32*)&prim->u0 = face->uv0;
            gte_stflg(&work->flag);
            if (work->flag & 0x60000) {
                shard->done = 1;
            } else {
                gte_nclip();
                *(u16*)&prim->u2 = face->uv2;
                *(u16*)&prim->u3 = face->uv3;
                gte_stopz(&work->opz);
                if (work->opz != 0) {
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
        }
    }
    work->shards = shard;
    work->prim = prim;
    return face;
}

void* MagicAddShadedTriangleShards(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    s32 count = *(s32*)list;
    s32 shift = 14 - work->otLen;
    MagicShadedTriangle* face = (MagicShadedTriangle*)(list + 1);
    MagicShard* shard = work->shards;
    s32 i;
    POLY_G3* prim = work->prim;

    for (i = 0; i < count; i++, face++, shard++) {
        if (!shard->done) {
            work->origin = shard->center;
            work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
            work->vertices[0].vx -= work->origin.vx;
            work->vertices[0].vy -= work->origin.vy;
            work->vertices[0].vz -= work->origin.vz;
            work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
            work->vertices[1].vx -= work->origin.vx;
            work->vertices[1].vy -= work->origin.vy;
            work->vertices[1].vz -= work->origin.vz;
            work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
            work->vertices[2].vx -= work->origin.vx;
            work->vertices[2].vy -= work->origin.vy;
            work->vertices[2].vz -= work->origin.vz;
            work->matrix.t[0] = work->origin.vx + shard->offset.vx;
            work->matrix.t[1] = work->origin.vy + shard->offset.vy;
            work->matrix.t[2] = work->origin.vz + shard->offset.vz;
            if (!g_BattlePaused) {
                shard->angles[0] += shard->spin.vx;
                shard->angles[2] += shard->spin.vz;
                shard->offset.vx += shard->velocity[0];
                shard->offset.vy += shard->velocity[1];
                shard->offset.vz += shard->velocity[2];
                shard->velocity[1] += shard->gravity;
                shard->gravity += shard->gravity >> 4;
            }
            RotMatrix((SVECTOR*)shard->angles, &work->matrix);
            CompMatrix(&work->view, &work->matrix, &work->matrix);
            gte_SetRotMatrix(&work->matrix);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            *(u32*)&prim->r0 = face->colors[0];
            *(u32*)&prim->r1 = face->colors[1];
            *(u32*)&prim->r2 = face->colors[2];
            setlen(prim, 6);
            setcode(prim, 0x32);
            gte_stflg(&work->flag);
            if (work->flag & 0x60000) {
                shard->done = 1;
            } else {
                gte_nclip();
                gte_stopz(&work->opz);
                if (work->opz != 0) {
                    gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                    gte_avsz3();
                    gte_stotz(&work->otz);
                    addPrim(&work->ot[work->otz >> shift], prim);
                    prim++;
                }
            }
        }
    }
    work->shards = shard;
    work->prim = prim;
    return face;
}

void* MagicAddShadedQuadShards(MagicIceWork* work, u8* vertices, MagicFaceList* list, s32 depth) {
    s32 count = *(s32*)list;
    s32 shift = 14 - work->otLen;
    MagicShadedQuad* face = (MagicShadedQuad*)(list + 1);
    MagicShard* shard = work->shards;
    s32 i;
    POLY_G4* prim = work->prim;

    for (i = 0; i < count; i++, face++, shard++) {
        if (!shard->done) {
            work->origin = shard->center;
            work->vertices[0] = *(SVECTOR*)(vertices + face->vertices[0]);
            work->vertices[0].vx -= work->origin.vx;
            work->vertices[0].vy -= work->origin.vy;
            work->vertices[0].vz -= work->origin.vz;
            work->vertices[1] = *(SVECTOR*)(vertices + face->vertices[1]);
            work->vertices[1].vx -= work->origin.vx;
            work->vertices[1].vy -= work->origin.vy;
            work->vertices[1].vz -= work->origin.vz;
            work->vertices[2] = *(SVECTOR*)(vertices + face->vertices[2]);
            work->vertices[2].vx -= work->origin.vx;
            work->vertices[2].vy -= work->origin.vy;
            work->vertices[2].vz -= work->origin.vz;
            work->vertices[3] = *(SVECTOR*)(vertices + face->vertices[3]);
            work->vertices[3].vx -= work->origin.vx;
            work->vertices[3].vy -= work->origin.vy;
            work->vertices[3].vz -= work->origin.vz;
            work->matrix.t[0] = work->origin.vx + shard->offset.vx;
            work->matrix.t[1] = work->origin.vy + shard->offset.vy;
            work->matrix.t[2] = work->origin.vz + shard->offset.vz;
            if (!g_BattlePaused) {
                shard->angles[0] += shard->spin.vx;
                shard->angles[2] += shard->spin.vz;
                shard->offset.vx += shard->velocity[0];
                shard->offset.vy += shard->velocity[1];
                shard->offset.vz += shard->velocity[2];
                shard->velocity[1] += shard->gravity;
                shard->gravity += shard->gravity >> 4;
            }
            RotMatrix((SVECTOR*)shard->angles, &work->matrix);
            CompMatrix(&work->view, &work->matrix, &work->matrix);
            gte_SetRotMatrix(&work->matrix);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            *(u32*)&prim->r0 = face->colors[0];
            *(u32*)&prim->r1 = face->colors[1];
            *(u32*)&prim->r2 = face->colors[2];
            *(u32*)&prim->r3 = face->colors[3];
            setlen(prim, 8);
            setcode(prim, 0x3a);
            gte_stflg(&work->flag);
            if (work->flag & 0x60000) {
                shard->done = 1;
            } else {
                gte_nclip();
                gte_stopz(&work->opz);
                if (work->opz != 0) {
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
        }
    }
    work->shards = shard;
    work->prim = prim;
    return face;
}

void* MagicAddShards(MagicIceWork* work, s32 depth) {
    s32* model = work->model;
    u8* vertices = (u8*)(model + 1);
    MagicFaceList* list = (MagicFaceList*)(vertices + *model);

    work->tpage = *(s32*)list & 0xFFFF0000;
    SetSpadStack(SPAD_STACK);
    list = MagicAddTexturedTriangleShards(work, vertices, list, depth);
    list = MagicAddTexturedQuadShards(work, vertices, list, depth);
    list = MagicAddShadedTriangleShards(work, vertices, list, depth);
    MagicAddShadedQuadShards(work, vertices, list, depth);
    ResetSpadStack();
    return work->prim;
}
