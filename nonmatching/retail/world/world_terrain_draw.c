// C equivalent of src/retail/world/world_terrain_draw.s (4 functions).
// Uses real WORLD types and PsyQ GTE macros from inline_c.h.
#include <inline_c.h>
#include "../../../src/retail/world/world_camera.h"
#include "../../../src/retail/world/world_movement.h"
#include "../../../src/retail/world/world_render.h"
#include "../../../src/retail/world/world_terrain.h"
#include "../../../src/retail/world/world_track.h"
#include "../../../src/retail/world/world_chunk.h"

#define SCRATCH_VERTS ((SVECTOR*)0x1F800000)
#define WORLD_TRANSFORM_COUNT 122 // 0x3D0 / sizeof(SVECTOR)
#define WORLD_PROJECT_TRIPLES 42  // 0x2A triples = 126 vertices

typedef struct {
    u16 x;
    u16 y;
    u16 sz;
    u8 xOnScreen;
    u8 yOnScreen;
} WorldProjectedVertex;

#define SCRATCH_PROJ ((WorldProjectedVertex*)0x1F800000)

// Copies 122 vertices to scratchpad and lowers distant ones for the curved horizon.
// Matches the 1-vertex pipeline of the assembly: iteration i adjusts vertex i-1 using
// the previous iteration's projected depth and screen X.
void WorldTransformVertices(SVECTOR* vertices, s32 distance) {
    SVECTOR* scratch = SCRATCH_VERTS;
    s32 prevDepth = 0;
    s32 prevSxy = 0;
    s32 i;

    __asm__ volatile("mtc2 $zero,$9; mtc2 $zero,$11");
    for (i = 0; i < WORLD_TRANSFORM_COUNT; i++) {
        s32 sz;

        scratch[i] = vertices[i];
        gte_ldv0(&vertices[i]);
        gte_rtps();
        if (prevDepth - distance > 0) {
            u32 drop = (u32)(prevDepth - distance) >> 6;
            s32 dx = (s16)prevSxy - 160;
            if (dx < 0) {
                dx = -dx;
            }
            drop += (u32)dx >> 5;
            scratch[i - 1].vy -= (s16)(drop * drop);
        }
        __asm__ volatile("mfc2 %0,$19; nop" : "=r"(sz));
        __asm__ volatile("mfc2 %0,$14; nop" : "=r"(prevSxy));
        prevDepth = sz >> 2;
    }
}

// Projects 42 triples (126 vertices) in scratchpad and marks on-screen X/Y flags for the
// previous triple on each iteration (triples 0..40).
void WorldProjectVertices(void) {
    SVECTOR* sv = SCRATCH_VERTS;
    WorldProjectedVertex* pv = SCRATCH_PROJ;
    s32 t;

    for (t = 0; t < WORLD_PROJECT_TRIPLES; t++) {
        s32 base = t * 3;
        u32 sxy0, sxy1, sxy2;
        u32 sz1, sz2, sz3;

        gte_ldv3(&sv[base], &sv[base + 1], &sv[base + 2]);
        gte_rtpt();
        if (t > 0) {
            s32 prev = base - 3;
            s32 k;
            for (k = 0; k < 3; k++) {
                pv[prev + k].xOnScreen = (pv[prev + k].x < 320);
                pv[prev + k].yOnScreen = (pv[prev + k].y < 240);
            }
        }
        __asm__ volatile("mfc2 %0,$12; nop" : "=r"(sxy0));
        __asm__ volatile("mfc2 %0,$17; nop" : "=r"(sz1));
        __asm__ volatile("mfc2 %0,$13; nop" : "=r"(sxy1));
        __asm__ volatile("mfc2 %0,$18; nop" : "=r"(sz2));
        __asm__ volatile("mfc2 %0,$14; nop" : "=r"(sxy2));
        __asm__ volatile("mfc2 %0,$19; nop" : "=r"(sz3));
        *(u32*)&pv[base + 0].x = sxy0;
        *(u32*)&pv[base + 0].sz = sz1;
        *(u32*)&pv[base + 1].x = sxy1;
        *(u32*)&pv[base + 1].sz = sz2;
        *(u32*)&pv[base + 2].x = sxy2;
        *(u32*)&pv[base + 2].sz = sz3;
    }
}

// Adds visible triangles of a chunk to g_WorldOt.
void WorldDrawTriangles(WorldTriangle* triangles, WorldTriangle* end, SVECTOR* normals, u_long* prims) {
    WorldProjectedVertex* pv = SCRATCH_PROJ;
    POLY_GT3* prim = (POLY_GT3*)prims;
    WorldTriangle* tri = triangles;

    do {
        s32 i0 = tri->vertices[0] & 0x7F;
        s32 i1 = tri->vertices[1] & 0x7F;
        s32 i2 = tri->vertices[2] & 0x7F;
        WorldProjectedVertex* v0 = &pv[i0];
        WorldProjectedVertex* v1 = &pv[i1];
        WorldProjectedVertex* v2 = &pv[i2];
        u32 xVis = v0->xOnScreen | v1->xOnScreen | v2->xOnScreen;
        u32 yVis = v0->yOnScreen | v1->yOnScreen | v2->yOnScreen;

        gte_ldsxy3(*(u32*)&v0->x, *(u32*)&v1->x, *(u32*)&v2->x);
        gte_nclip();
        if (xVis != 0 && yVis != 0) {
            s32 nclip;

            gte_stopz(&nclip);
            if (g_WorldTrackLastTriangle != NULL && g_WorldTrackLastTriangle == tri) {
                g_WorldTrackLastTriangle = NULL;
            }
            if (nclip >= 0) {
                s32 z0 = v0->sz;
                s32 z1 = v1->sz;
                s32 z2 = v2->sz;
                s32 maxZ = z0;
                u32 palOffset = 0;
                u32 texIdx;
                u32 palWord;
                u32 uvWord0;
                u32 uvWord1;
                OT_TYPE* otSlot;

                if (z1 > maxZ) {
                    maxZ = z1;
                }
                if (z2 > maxZ) {
                    maxZ = z2;
                }

                gte_ldrgb(&prim->r0);
                gte_ldv3(&normals[i0], &normals[i1], &normals[i2]);

                if (maxZ <= g_WorldCenterDistance) {
                    s32 x0 = (s16)v0->x, x1 = (s16)v1->x, x2 = (s16)v2->x;
                    s32 y0 = (s16)v0->y, y1 = (s16)v1->y, y2 = (s16)v2->y;
                    if ((x0 < 160 || x1 < 160 || x2 < 160) && (x0 > 160 || x1 > 160 || x2 > 160) &&
                        (y0 < 160 || y1 < 160 || y2 < 160) && (y0 > 160 || y1 > 160 || y2 > 160)) {
                        g_WorldTiltInput = 1;
                    }
                }

                gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
                __asm__ volatile("nop; nop; .word 0x4AD80420"); // nct

                if (g_WorldPaletteDistance != 0 && maxZ > g_WorldPaletteDistance) {
                    palOffset = ((u32)(maxZ - g_WorldPaletteDistance) >> 3) & 0xFFC0;
                    if (palOffset > 0x3C0) {
                        palOffset = 0x3C0;
                    }
                }

                texIdx = (((u32)tri->flags & 1) << 8) | tri->texture;
                palWord = g_WorldPalettes[texIdx];
                uvWord0 = *(u32*)&tri->uvs[0];
                uvWord1 = *(u32*)&tri->uvs[4];
                *(u32*)&prim->u0 = (uvWord0 & 0xFFFF) | (((palWord & 0xFFFF) + palOffset) << 16);
                *(u32*)&prim->u1 = (uvWord0 >> 16) | (palWord & 0xFFFF0000);
                *(u32*)&prim->u2 = uvWord1;

                otSlot = &g_WorldOt[((u32)maxZ >> 4) & 0x3FFF];
                prim->tag = (prim->tag & 0xFF000000) | (*otSlot & 0x00FFFFFF);
                *otSlot = (u32)prim & 0x00FFFFFF;

                gte_strgb3(&prim->r0, &prim->r1, &prim->r2);
                prim++;
            }
        }
        tri++;
    } while (tri < end);
}

// Tests whether `position` (in XZ) lies inside `triangle` (vertices in scratchpad) and writes
// the interpolated height into `*height`.
s32 WorldTriangleContains(WorldTriangle* triangle, SVECTOR* position, s32* height) {
    SVECTOR* v0 = &SCRATCH_VERTS[triangle->vertices[0] & 0x7F];
    SVECTOR* v1 = &SCRATCH_VERTS[triangle->vertices[1] & 0x7F];
    SVECTOR* v2 = &SCRATCH_VERTS[triangle->vertices[2] & 0x7F];
    s32 e0x, e0z, e1x, e1z, e2x, e2z;
    s32 p0x, p0z, p1x, p1z, p2x, p2z;
    s32 nx, ny, nz;

    // 2D XZ edge tests using GTE OP (16-bit signed truncated inputs via ctc2/mtc2).
    e0x = (s16)(v1->vx - v0->vx);
    e0z = (s16)(v1->vz - v0->vz);
    p0x = (s16)(position->vx - v0->vx);
    p0z = (s16)(position->vz - v0->vz);
    if (e0z * p0x - e0x * p0z > 0) {
        return 0;
    }

    e1x = (s16)(v2->vx - v1->vx);
    e1z = (s16)(v2->vz - v1->vz);
    p1x = (s16)(position->vx - v1->vx);
    p1z = (s16)(position->vz - v1->vz);
    if (e1z * p1x - e1x * p1z > 0) {
        return 0;
    }

    e2x = (s16)(v0->vx - v2->vx);
    e2z = (s16)(v0->vz - v2->vz);
    p2x = (s16)(position->vx - v2->vx);
    p2z = (s16)(position->vz - v2->vz);
    if (e2z * p2x - e2x * p2z > 0) {
        return 0;
    }

    // 3D cross product (v1 - v0) x (v2 - v0) via GTE OP semantics (s16-truncated operands).
    {
        s32 ax = (s16)(v1->vx - v0->vx);
        s32 ay = (s16)(v1->vy - v0->vy);
        s32 az = (s16)(v1->vz - v0->vz);
        s32 bx = (s16)(v2->vx - v0->vx);
        s32 by = (s16)(v2->vy - v0->vy);
        s32 bz = (s16)(v2->vz - v0->vz);

        nx = (ay * bz - az * by) >> 8;
        ny = (az * bx - ax * bz) >> 8;
        nz = (ax * by - ay * bx) >> 8;
    }

    if (ny != 0) {
        s32 num = ny * v0->vy + nx * (v0->vx - position->vx) + nz * (v0->vz - position->vz);
        *height = num / ny;
    } else {
        *height = (v0->vy + v1->vy + v2->vy) / 3;
    }
    return 1;
}
