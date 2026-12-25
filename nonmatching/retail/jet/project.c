// C equivalent of src/retail/jet/project.s (6 functions).
// Uses real JET/Ride types and PsyQ GTE macros from inline_o.h (via jet_private.h).
#include "../../../src/retail/jet/jet_private.h"

#define MODEL_MAX_OTZ 4096
#define TRACK_MAX_OTZ 4000
#define TRACK_CLUT 0x7801
#define TRACK_TPAGE 0x2C
#define TRACK_GREY 0x808080
#define FT4_GPU_CODE 0x2C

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

static inline POLY_G3* DrawModelTrisShift(RideModelDrawArgs* args, s32 otShift) {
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
            if (otShift != 0) {
                otz = (s32)((u32)otz >> otShift);
            }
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

void JetProjectBox(SVECTOR* points, u_long* screen) {
    gte_ldv3(&points[0], &points[1], &points[2]);
    gte_rtpt();
    gte_stsxy3(&screen[0], &screen[1], &screen[2]);
    gte_ldv3(&points[3], &points[4], &points[5]);
    gte_rtpt();
    gte_stsxy3(&screen[3], &screen[4], &screen[5]);
    gte_ldv3(&points[6], &points[7], &points[8]);
    gte_rtpt();
    __asm__ volatile("swc2 $12,0(%0); swc2 $13,4(%0)" : : "r"(&screen[6]) : "memory");
}

void JetProject3Points(SVECTOR* points, u_long* screen) {
    gte_ldv3(&points[0], &points[1], &points[2]);
    gte_rtpt();
    gte_stsxy3(&screen[0], &screen[1], &screen[2]);
}

POLY_G3* JetDrawModelTris(RideModelDrawArgs* args) {
    return DrawModelTrisShift(args, 0);
}

POLY_G3* JetDrawModelTrisUI(RideModelDrawArgs* args) {
    return DrawModelTrisShift(args, 4);
}

POLY_G3* JetDrawTriangle(RideTriangle* triangle, POLY_G3* prim, OT_TYPE* ot, RideTriangle* sameTriangle) {
    s32 ir0_0, ir0_1;
    s32 nclip = ProjectModelTriangle(triangle, &ir0_0, &ir0_1);

    if (nclip >= 0) {
        s32 otz;

        gte_avsz3();
        gte_stotz(&otz);
        if (otz > 0 && otz <= TRACK_MAX_OTZ) {
            gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
            gte_ldrgb(&triangle->c2);
            gte_dpcs();
            gte_strgb(&prim->r2);
            __asm__ volatile("mtc2 %0,$8" : : "r"(ir0_1));
            gte_ldrgb(&triangle->c1);
            gte_dpcs();
            gte_strgb(&prim->r1);
            __asm__ volatile("mtc2 %0,$8" : : "r"(ir0_0));
            gte_ldrgb(&triangle->c0);
            gte_dpcs();
            gte_strgb(&prim->r0);
            prim = (POLY_G3*)LinkGpuPacket(&ot[otz], prim);
            prim++;
        }
    }
    return prim;
}

POLY_FT4* JetDrawTrackQuad(SVECTOR* left, POLY_FT4* prim, OT_TYPE* ot, SVECTOR* right) {
    s32 otz;

    gte_ldv3(&left[0], &right[1], &left[8]);
    gte_rtpt();
    gte_avsz3();
    gte_stotz(&otz);
    if (otz > 0 && otz <= TRACK_MAX_OTZ) {
        u32 grey = TRACK_GREY;

        gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
        gte_ldv0(&right[9]);
        gte_rtps();
        gte_stsxy2(&prim->x3);

        gte_ldrgb(&grey);
        gte_dpcs();
        gte_strgb(&prim->r0);
        prim->code = FT4_GPU_CODE;

        *(u32*)&prim->u0 = (TRACK_CLUT << 16) | 0x0000;
        *(u32*)&prim->u1 = (TRACK_TPAGE << 16) | 0x001F;
        *(u32*)&prim->u2 = 0x1F00;
        *(u32*)&prim->u3 = 0x1F1F;
        prim = (POLY_FT4*)LinkGpuPacket(&ot[otz], prim);
        prim++;
    }
    return prim;
}
