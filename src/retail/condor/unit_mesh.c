//! PSYQ=3.3
#include "condor.h"

// Builds the triangles of a unit from its shape, which has an offset for each kind of unit, then
// one for each of its frames.

#define CONDOR_SHAPES 0x801B0000

#define CONDOR_COPY_VERT(dst, src)                                                                 \
    (dst)->vx = (src)->x;                                                                          \
    (dst)->vy = (src)->y;                                                                          \
    (dst)->vz = (src)->z

void CondorBuildUnitMesh(CondorUnit* unit, s16 slot) {
    CondorFxTri* tri;
    CondorShapeTri* shape;
    CondorFileVec* verts;
    CondorFileVec* vert;
    POLY_GT3* poly;
    u16* data;
    s32 offset;
    u8* start;
    u8* file;
    s32 count;
    s32 i;

    tri = g_CondorFxMeshes[slot].tris;
    file = (u8*)CONDOR_SHAPES;
    data = (u16*)file + (((s32*)file + unit->frame)[((u16*)file)[unit->type] >> 2] >> 1);
    start = (u8*)data;
    count = *(u8*)data;
    data++;
    offset = *data;
    data++;
    shape = (CondorShapeTri*)data;
    offset += (s32)start;
    verts = (CondorFileVec*)offset;
    g_CondorTerrainTris[slot].tris = tri;
    g_CondorFxMeshes[slot].triCount = count;
    g_CondorTerrainTris[slot].count = count;
    for (i = 0; i < count; i++) {
        if (slot == 0) {
            poly = &tri->polys[g_CondorBufIdx];
            poly->r0 = poly->r1 = poly->r2 = unit->deadTimer;
            poly->g0 = poly->b0 = poly->g1 = poly->b1 = poly->g2 = poly->b2 = 0;
        } else {
            tri->polys[0].r0 = tri->polys[0].r1 = tri->polys[0].r2 = 0x40;
            tri->polys[0].g0 = tri->polys[0].b0 = tri->polys[0].g1 = tri->polys[0].b1 = tri->polys[0].g2 = tri->polys[0].b2 = 0;
            tri->polys[1].r0 = tri->polys[1].r1 = tri->polys[1].r2 = 0x40;
            tri->polys[1].g0 = tri->polys[1].b0 = tri->polys[1].g1 = tri->polys[1].b1 = tri->polys[1].g2 = tri->polys[1].b2 = 0;
        }
        vert = &verts[shape->v0];
        CONDOR_COPY_VERT(&tri->verts[0], vert);
        vert = &verts[shape->v1];
        CONDOR_COPY_VERT(&tri->verts[1], vert);
        vert = &verts[shape->v2];
        CONDOR_COPY_VERT(&tri->verts[2], vert);
        tri++;
        shape++;
    }
}

// Shades of blue instead of the colors of the shape.
#define CONDOR_BLUE_SHADE(r, g, b, r1, g1, b1)                                                     \
    shade = r1;                                                                                    \
    old = shade;                                                                                   \
    if (old < g1) {                                                                                \
        shade = g1;                                                                                \
    }                                                                                              \
    old = shade;                                                                                   \
    if (old < b1) {                                                                                \
        shade = b1;                                                                                \
    }                                                                                              \
    b = shade;                                                                                     \
    r = g = shade >> 1

void CondorShowUnitFrame(CondorUnit* unit) {
    CondorUnitTri* tri;
    CondorShapeTri* shape;
    CondorFileVec* verts;
    CondorFileVec* vert;
    POLY_G3* poly;
    u16* data;
    s32 offset;
    u8* start;
    u8* file;
    s32 count;
    s32 i;
    s32 index;
    u8 shade;
    s32 old;

    index = unit->pad08;
    file = (u8*)CONDOR_SHAPES;
    data = (u16*)file + (((s32*)file + unit->frame)[((u16*)file)[unit->type] >> 2] >> 1);
    tri = g_CondorUnitMeshes[index].tris;
    start = (u8*)data;
    count = *(u8*)data;
    data++;
    offset = *data;
    data++;
    shape = (CondorShapeTri*)data;
    offset += (s32)start;
    verts = (CondorFileVec*)offset;
    g_CondorColorQueue[g_CondorColorQueueCount].tris = tri;
    g_CondorUnitMeshes[index].triCount = count;
    g_CondorColorQueue[g_CondorColorQueueCount].shape = shape;
    g_CondorColorQueue[g_CondorColorQueueCount].count = count;
    if (g_CondorBlueTint != 0) {
        g_CondorColorQueue[g_CondorColorQueueCount].count = count | 0x8000;
    }
    g_CondorColorQueueCount++;
    for (i = 0; i < count; i++) {
        poly = &tri->polys[g_CondorBufIdx];
        if (g_CondorBlueTint == 0) {
            poly->r0 = shape->r0;
            poly->g0 = shape->g0;
            poly->b0 = shape->b0;
            poly->r1 = shape->r1;
            poly->g1 = shape->g1;
            poly->b1 = shape->b1;
            poly->r2 = shape->r2;
            poly->g2 = shape->g2;
            poly->b2 = shape->b2;
        } else {
            CONDOR_BLUE_SHADE(poly->r0, poly->g0, poly->b0, shape->r0, shape->g0, shape->b0);
            CONDOR_BLUE_SHADE(poly->r1, poly->g1, poly->b1, shape->r1, shape->g1, shape->b1);
            CONDOR_BLUE_SHADE(poly->r2, poly->g2, poly->b2, shape->r2, shape->g2, shape->b2);
        }
        vert = &verts[shape->v0];
        CONDOR_COPY_VERT(&tri->verts[0], vert);
        vert = &verts[shape->v1];
        CONDOR_COPY_VERT(&tri->verts[1], vert);
        vert = &verts[shape->v2];
        CONDOR_COPY_VERT(&tri->verts[2], vert);
        tri++;
        shape++;
    }
}
