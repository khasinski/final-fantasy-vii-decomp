//! PSYQ=3.3
#include "condor.h"

#define SWAP_BYTES(v) ((((v) >> 8) & 0xFF) | (v) << 8)

static inline void CondorTurnAxes(SVECTOR* out, CondorFileVec* in) {
    out->vx = in->x;
    out->vy = in->y;
    out->vz = in->z;
}

// 1 difference, at 0x12240: the pointer into the triangles starts from s2 instead of a1.

// Turns the triangles of the file around and works out where their corners are on the map.
void CondorLoadNav(CondorNavFile* file, CondorNavTri* tri) {
    LINE_F4* line;
    LINE_F4* line2;
    CondorFileTri* in;
    long sxy;
    long p;
    long flag;
    s16 i;
    u16 neighbor;

    line = ((CondorNav*)tri)->lines[0];
    line2 = ((CondorNav*)tri)->lines[1];
    g_CondorCamX = 0x60;
    g_CondorCamY = 0x198;
    g_CondorNavTriCount = file->countLow + (file->countHigh << 8);
    in = file->tris;
    for (i = 0; i < g_CondorNavTriCount; i++) {
        SetLineF4(line);
        SetShadeTex(line, 1);
        CondorTurnAxes(&tri->normal, &in->normal);
        CondorTurnAxes(&tri->verts[0], &in->verts[0]);
        CondorTurnAxes(&tri->verts[1], &in->verts[1]);
        CondorTurnAxes(&tri->verts[2], &in->verts[2]);
        tri->normal.vy = in->normal.z;
        tri->verts[0].vy = in->verts[0].z;
        tri->verts[1].vy = in->verts[1].z;
        tri->verts[2].vy = in->verts[2].z;
        tri->normal.vz = -in->normal.y;
        tri->verts[0].vz = -in->verts[0].y;
        tri->verts[1].vz = -in->verts[1].y;
        tri->verts[2].vz = -in->verts[2].y;
        RotTransPers(&tri->verts[0], &sxy, &p, &flag);
        tri->corners[0].vx = sxy - g_CondorBgTrans.vx - 160;
        tri->corners[0].vy = (sxy >> 16) - g_CondorBgTrans.vy - 120;
        RotTransPers(&tri->verts[1], &sxy, &p, &flag);
        tri->corners[1].vx = sxy - g_CondorBgTrans.vx - 160;
        tri->corners[1].vy = (sxy >> 16) - g_CondorBgTrans.vy - 120;
        RotTransPers(&tri->verts[2], &sxy, &p, &flag);
        tri->corners[2].vx = sxy - g_CondorBgTrans.vx - 160;
        tri->corners[2].vy = (sxy >> 16) - g_CondorBgTrans.vy - 120;
        tri->neighbors[0] = in->neighbors[0];
        tri->neighbors[1] = in->neighbors[1];
        tri->neighbors[2] = in->neighbors[2];
        neighbor = tri->neighbors[0];
        tri->neighbors[0] = SWAP_BYTES(neighbor);
        neighbor = tri->neighbors[1];
        tri->neighbors[1] = SWAP_BYTES(neighbor);
        neighbor = tri->neighbors[2];
        tri->neighbors[2] = SWAP_BYTES(neighbor);
        CondorSetNavBounds(tri);
        setRGB0(line, 128, 0, 0);
        *line2 = *line;
        line2++;
        tri++;
        in++;
        line++;
    }
}
