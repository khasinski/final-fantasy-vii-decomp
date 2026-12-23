//! PSYQ=3.3 CC1=2.6.3

#include "riva.h"

extern s32 g_MagicSphereModel[];

// BattleSetMatrixPosition for the view of the scene.
MATRIX* MagicSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m) {
    VECTOR direction;
    s32 flag;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(pos, (VECTOR*)m->t, &flag);
    if (depthBias != 0) {
        VectorNormal((VECTOR*)m->t, &direction);
        m->t[0] += (depthBias * direction.vx) >> 12;
        m->t[1] += (depthBias * direction.vy) >> 12;
        m->t[2] += (depthBias * direction.vz) >> 12;
    }
    return m;
}

// Every face of the sphere flies off in the direction of its centre.
void MagicSetupBurst(void) {
    SVECTOR* verts;
    s16* face;
    s32 v0;
    s32 v1;
    s32 v2;
    s32 v3;
    s32 count;
    s32 i;
    s32 n;

    verts = (SVECTOR*)(g_MagicSphereModel + 1);
    face = (s16*)&verts[VERTEX_INDEX(*(s32*)g_MagicSphereModel)];
    count = *face;
    face += 2;
    n = 0;
    for (i = 0; i < count; i++) {
        v0 = VERTEX_INDEX(face[0]);
        v1 = VERTEX_INDEX(face[1]);
        v2 = VERTEX_INDEX(face[2]);
        g_MagicFaceVelocities[n].vx = (verts[v0].vx + verts[v1].vx + verts[v2].vx) / 6;
        g_MagicFaceVelocities[n].vy = (verts[v0].vy + verts[v1].vy + verts[v2].vy) / 6;
        g_MagicFaceVelocities[n].vz = (verts[v0].vz + verts[v1].vz + verts[v2].vz) / 6;
        g_MagicFaceOffsets[n].vx = g_MagicFaceOffsets[n].vy = g_MagicFaceOffsets[n].vz = 0;
        face += 8;
        n++;
    }
    count = *face;
    face += 2;
    for (i = 0; i < count; i++) {
        v0 = VERTEX_INDEX(face[0]);
        v1 = VERTEX_INDEX(face[1]);
        v2 = VERTEX_INDEX(face[2]);
        v3 = VERTEX_INDEX(face[3]);
        face += 10;
        g_MagicFaceVelocities[n].vx = (verts[v0].vx + verts[v1].vx + verts[v2].vx + verts[v3].vx) / 8;
        g_MagicFaceVelocities[n].vy = (verts[v0].vy + verts[v1].vy + verts[v2].vy + verts[v3].vy) / 8;
        g_MagicFaceVelocities[n].vz = (verts[v0].vz + verts[v1].vz + verts[v2].vz + verts[v3].vz) / 8;
        g_MagicFaceOffsets[n].vx = g_MagicFaceOffsets[n].vy = g_MagicFaceOffsets[n].vz = 0;
        n++;
    }
    g_MagicFaceCount = n;
}
