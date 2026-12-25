// C equivalent of src/retail/highway/project.s (8 functions).
// Uses real HIGHWAY/Ride types and PsyQ GTE macros from inline_o.h (via highway_private.h).
#include "../../../src/retail/highway/highway_private.h"

#define MODEL_MAX_OTZ 4096
#define FT3_COLOR 0x26808080
#define GT3_COLOR 0x36808080

static inline void* LinkGpuPacket(OT_TYPE* slot, void* prim) {
    u32* p = (u32*)prim;
    u32 oldSlot = *slot;
    u32 addr24 = (u32)prim & 0x00FFFFFF;

    *p = (*p & 0xFF000000) | (oldSlot & 0x00FFFFFF);
    *slot = (oldSlot & 0xFF000000) | addr24;
    return (void*)addr24;
}

static inline s32 ProjectModelTriangle(RideTriangle* tri, s32* ir0_0, s32* ir0_1) {
    s32 nclip;

    gte_ldv0(&tri->v0);
    gte_rtps();
    __asm__ volatile("mfc2 %0,$8; nop" : "=r"(*ir0_0));
    gte_ldv0(&tri->v1);
    gte_rtps();
    __asm__ volatile("mfc2 %0,$8; nop" : "=r"(*ir0_1));
    gte_ldv0(&tri->v2);
    gte_rtps();
    gte_nclip();
    gte_stopz(&nclip);
    return nclip;
}

POLY_G3* HighwayDrawModelTris(RideModelDrawArgs* args) {
    RideTriangle* tri = args->tris;
    POLY_G3* prim = args->prim;
    OT_TYPE* ot = args->ot;
    s32 count = args->model->triCount;

    do {
        s32 ir0_0, ir0_1;
        s32 nclip = ProjectModelTriangle(tri, &ir0_0, &ir0_1);

        if (nclip >= 0) {
            s32 otz;

            gte_avsz3();
            gte_stotz(&otz);
            if (otz > 0 && otz <= MODEL_MAX_OTZ) {
                gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                gte_ldrgb(&tri->c2);
                gte_dpcs();
                gte_strgb(&prim->r2);
                __asm__ volatile("mtc2 %0,$8" : : "r"(ir0_1));
                gte_ldrgb(&tri->c1);
                gte_dpcs();
                gte_strgb(&prim->r1);
                __asm__ volatile("mtc2 %0,$8" : : "r"(ir0_0));
                gte_ldrgb(&tri->c0);
                gte_dpcs();
                gte_strgb(&prim->r0);
                prim = (POLY_G3*)LinkGpuPacket(&ot[otz], prim);
                prim++;
            }
        }
        tri++;
        count--;
    } while (count != 0);
    return prim;
}

POLY_G3* HighwayDrawBackdropTris(RideModelDrawArgs* args) {
    RideTriangle* tri = args->tris;
    POLY_G3* prim = args->prim;
    OT_TYPE* ot = args->ot;
    s32 count = args->model->triCount;

    do {
        s32 ir0_0, ir0_1;
        s32 nclip = ProjectModelTriangle(tri, &ir0_0, &ir0_1);

        if (nclip >= 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            *(u32*)&prim->r2 = *(u32*)&tri->c2;
            *(u32*)&prim->r1 = *(u32*)&tri->c1;
            *(u32*)&prim->r0 = *(u32*)&tri->c0;
            prim = (POLY_G3*)LinkGpuPacket(ot, prim);
            prim++;
        }
        tri++;
        count--;
    } while (count != 0);
    return prim;
}

POLY_GT3* HighwayDrawBackdropGT3(RideTexturedTriangle* triangle, POLY_GT3* prim, OT_TYPE* ot) {
    s32 nclip;

    gte_ldv3(&triangle->v0, &triangle->v1, &triangle->v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&nclip);
    gte_avsz3();
    if (nclip >= 0) {
        gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
        *(u32*)&prim->r0 = GT3_COLOR;
        *(u32*)&prim->r1 = GT3_COLOR;
        *(u32*)&prim->r2 = GT3_COLOR;
        *(u32*)&prim->u0 = triangle->uv0Clut;
        *(u32*)&prim->u1 = triangle->uv1TPage;
        *(u32*)&prim->u2 = triangle->uv2;
        prim = (POLY_GT3*)LinkGpuPacket(ot, prim);
        prim++;
    }
    return prim;
}

POLY_FT3* HighwayDrawBackdropFT3(RideTexturedTriangle* triangle, POLY_FT3* prim, OT_TYPE* ot) {
    s32 nclip;

    gte_ldv3(&triangle->v0, &triangle->v1, &triangle->v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&nclip);
    gte_avsz3();
    if (nclip >= 0) {
        gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
        *(u32*)&prim->r0 = FT3_COLOR;
        *(u32*)&prim->u0 = triangle->uv0Clut;
        *(u32*)&prim->u1 = triangle->uv1TPage;
        *(u32*)&prim->u2 = triangle->uv2;
        prim = (POLY_FT3*)LinkGpuPacket(ot, prim);
        prim++;
    }
    return prim;
}

POLY_GT3* HighwayDrawDepthGT3(RideTexturedTriangle* triangle, POLY_GT3* prim, OT_TYPE* ot) {
    s32 nclip;

    gte_ldv3(&triangle->v0, &triangle->v1, &triangle->v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&nclip);
    if (nclip >= 0) {
        s32 otz;

        gte_avsz3();
        gte_stotz(&otz);
        if (otz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            *(u32*)&prim->r0 = GT3_COLOR;
            *(u32*)&prim->r1 = GT3_COLOR;
            *(u32*)&prim->r2 = GT3_COLOR;
            *(u32*)&prim->u0 = triangle->uv0Clut;
            *(u32*)&prim->u1 = triangle->uv1TPage;
            *(u32*)&prim->u2 = triangle->uv2;
            prim = (POLY_GT3*)LinkGpuPacket(&ot[otz], prim);
            prim++;
        }
    }
    return prim;
}

POLY_FT3* HighwayDrawDepthFT3(RideTexturedTriangle* triangle, POLY_FT3* prim, OT_TYPE* ot) {
    s32 nclip;

    gte_ldv3(&triangle->v0, &triangle->v1, &triangle->v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&nclip);
    if (nclip >= 0) {
        s32 otz;

        gte_avsz3();
        gte_stotz(&otz);
        if (otz > 0) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            *(u32*)&prim->r0 = FT3_COLOR;
            *(u32*)&prim->u0 = triangle->uv0Clut;
            *(u32*)&prim->u1 = triangle->uv1TPage;
            *(u32*)&prim->u2 = triangle->uv2;
            prim = (POLY_FT3*)LinkGpuPacket(&ot[otz], prim);
            prim++;
        }
    }
    return prim;
}

void HighwayProject3Points(SVECTOR* points, u_long* screen) {
    gte_ldv3(&points[0], &points[1], &points[2]);
    gte_rtpt();
    gte_stsxy3(&screen[0], &screen[1], &screen[2]);
}

s32 HighwayCopyQuadUVs(s32* table, u32* uvs, s32 unused, POLY_FT4* prim) {
    s32 maxVal = table[4];

    if (table[5] > maxVal) {
        maxVal = table[5];
    }
    if (table[20] > maxVal) {
        maxVal = table[20];
    }
    if (table[21] > maxVal) {
        maxVal = table[21];
    }
    if (maxVal <= 4096) {
        *(u32*)&prim->u0 = uvs[0];
        *(u32*)&prim->u1 = uvs[1];
        *(u32*)&prim->u2 = uvs[2];
        *(u32*)&prim->u3 = uvs[3];
    }
    return maxVal;
}
