//! PSYQ=3.3
#include "condor.h"

s32 CondorCalcDirAngle(SVECTOR* from, SVECTOR* to);

// Which side of the triangle under a unit is the edge of the ground, 0 for none.
static inline s32 CondorFindEdge(CondorNavTri* tri) {
    if (tri->neighbors[0] == -1) return 1;
    if (tri->neighbors[1] == -1) return 2;
    if (tri->neighbors[2] == -1) return 3;
    return 0;
}

// Turns a unit that meets the edge of the ground so that it walks along it.
s16 CondorSlideAlongEdge(CondorUnit* unit) {
    SVECTOR now;
    SVECTOR before;
    CondorNavTri* tri;
    s32 edge;
    s16 kind;
    s32 side;
    s32 angle;

    tri = &g_CondorNavTris[unit->navTri];
    now.vx = unit->view.vx;
    now.vy = unit->view.vy;
    now.vz = 0;
    before.vx = g_CondorPrevView.vx;
    before.vy = g_CondorPrevView.vy;
    before.vz = 0;
    edge = CondorFindEdge(tri);
    kind = edge; switch (kind) {
    case 1:
        side = CondorCalcDirAngle(&tri->corners[0], &tri->corners[1]);
        break;
    case 2:
        side = CondorCalcDirAngle(&tri->corners[1], &tri->corners[2]);
        break;
    case 3:
        side = CondorCalcDirAngle(&tri->corners[2], &tri->corners[0]);
        break;
    }
    if (edge == 0) {
        return 0;
    }
    angle = 0x1000 - (CondorDirToAngle(&unit->vel.vx) & 0xFFF);
    if (((angle + side + 0x400) & 0xFFF) >= 0x800) {
        side = ((side + 0x800) & 0xFFF) - 0x40;
    } else {
        side += 0x40;
    }
    CondorAngleToVector((s16)side);
    unit->vel.vx = g_CondorLineStepX;
    unit->vel.vy = g_CondorLineStepY;
    return 1;
}
