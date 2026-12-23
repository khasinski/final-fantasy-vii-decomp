//! PSYQ=3.3
#include "condor.h"

// Builds the triangles of a unit from its shape, which has an offset for each kind of unit, then
// one for each of its frames.

static inline void CondorCopyVert(SVECTOR* dst, CondorFileVec* src) {
    dst->vx = src->x;
    dst->vy = src->y;
    dst->vz = src->z;
}

static inline void CondorCopyVerts(SVECTOR* out, CondorFileVec* verts, CondorShapeTri* shape) {
    CondorFileVec* vert;

    vert = &verts[shape->v0];
    CondorCopyVert(&out[0], vert);
    vert = &verts[shape->v1];
    CondorCopyVert(&out[1], vert);
    vert = &verts[shape->v2];
    CondorCopyVert(&out[2], vert);
}

void CondorBuildUnitMesh(CondorUnit* unit, s16 slot) {
    CondorFxTri* tri;
    CondorShapeTri* shape;
    CondorFileVec* verts;
    POLY_GT3* poly;
    u16* data;
    s32 offset;
    u8* start;
    CondorShapeFile* file;
    s32 count;
    s32 i;

    tri = g_CondorFxMeshes[slot].tris;
    file = (CondorShapeFile*)CONDOR_FILE;
    data = &file->halves[(&file->frames[unit->frame])[file->kinds[unit->type] >> 2] >> 1];
    start = (u8*)data;
    count = *(u8*)data;
    data++;
    offset = *data;
    data++;
    shape = (CondorShapeTri*)data;
    offset += (s32)start;
    verts = (CondorFileVec*)offset;
    g_CondorFxShapes[slot].tris = tri;
    g_CondorFxMeshes[slot].triCount = count;
    g_CondorFxShapes[slot].count = count;
    for (i = 0; i < count; i++) {
        if (slot == 0) {
            poly = &tri->polys[g_CondorBufIdx];
            poly->r0 = poly->r1 = poly->r2 = unit->deadTimer;
            poly->g0 = poly->b0 = poly->g1 = poly->b1 = poly->g2 = poly->b2 = 0;
        } else {
            tri->polys[0].r0 = tri->polys[0].r1 = tri->polys[0].r2 = 0x40;
            tri->polys[0].g0 = tri->polys[0].b0 = tri->polys[0].g1 = tri->polys[0].b1 = tri->polys[0].g2 =
                tri->polys[0].b2 = 0;
            tri->polys[1].r0 = tri->polys[1].r1 = tri->polys[1].r2 = 0x40;
            tri->polys[1].g0 = tri->polys[1].b0 = tri->polys[1].g1 = tri->polys[1].b1 = tri->polys[1].g2 =
                tri->polys[1].b2 = 0;
        }
        CondorCopyVerts(tri->verts, verts, shape);
        tri++;
        shape++;
    }
}

void CondorShowUnitFrame(CondorUnit* unit) {
    CondorUnitTri* tri;
    CondorShapeTri* shape;
    CondorFileVec* verts;
    POLY_G3* poly;
    u16* data;
    s32 offset;
    u8* start;
    CondorShapeFile* file;
    s32 count;
    s32 i;
    s32 index;

    index = unit->slot;
    file = (CondorShapeFile*)CONDOR_FILE;
    data = &file->halves[(&file->frames[unit->frame])[file->kinds[unit->type] >> 2] >> 1];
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
            CondorCopyColors(poly, shape);
        } else {
            CondorCopyBlueColors(poly, shape);
        }
        CondorCopyVerts(tri->verts, verts, shape);
        tri++;
        shape++;
    }
}
