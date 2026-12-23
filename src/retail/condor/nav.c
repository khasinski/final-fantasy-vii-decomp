//! PSYQ=3.3
#include "condor.h"

// The triangles of the ground.

// Whether an angle is not between two others, on the side where they are closer.
static inline s32 CondorAngleOutside(s16 angle, s16 side, s16 otherSide) {
    s16 high;
    s16 low;

    if (side >= otherSide) {
        high = side;
        low = otherSide;
    } else {
        high = otherSide;
        low = side;
    }
    if (high - low < 0x800) {
        if (high < angle || angle < low) {
            return 1;
        }
    } else {
        if (angle < high && low < angle) {
            return 1;
        }
    }
    return 0;
}

// The result is 0 for a point in the triangle. It looks at the point from two of the corners.
s16 CondorPointInTri(CondorNavTri* tri, s16 x, s16 y) {
    SVECTOR point;
    SVECTOR* corner;

    point.vx = x;
    point.vy = y;
    point.vz = 0;
    corner = &tri->corners[0];
    g_CondorPointAngle = CondorCalcDirAngle(corner, &point);
    g_CondorSideAngle0 = CondorCalcDirAngle(corner, &tri->corners[1]);
    g_CondorSideAngle1 = CondorCalcDirAngle(corner, &tri->corners[2]) + 8;
    if (CondorAngleOutside(g_CondorPointAngle, g_CondorSideAngle0, g_CondorSideAngle1)) {
        return 1;
    }
    corner = &tri->corners[1];
    g_CondorPointAngle = CondorCalcDirAngle(corner, &point);
    g_CondorSideAngle0 = CondorCalcDirAngle(corner, &tri->corners[2]);
    g_CondorSideAngle1 = CondorCalcDirAngle(corner, &tri->corners[0]);
    return CondorAngleOutside(g_CondorPointAngle, g_CondorSideAngle0, g_CondorSideAngle1);
}

// The number of the triangle where a unit is, -1 for none. The unit gets the slope of the ground.
s16 CondorFindNav(CondorUnit* unit) {
    CondorNavTri* tri;
    s16 i;
    s16 x;
    s16 y;
    s16 ox;
    s16 oy;

    tri = g_CondorNavTris;
    x = unit->view.vx;
    y = unit->view.vy;
    ox = x + 0x4000;
    oy = y + 0x4000;

    for (i = 0; i < g_CondorNavTriCount; i++, tri++) {
        if (ox < tri->minX || ox > tri->maxX) {
            continue;
        }
        if (oy < tri->minY || oy > tri->maxY) {
            continue;
        }
        if (CondorPointInTri(tri, x, y) == 0) {
            unit->angle.vx = tri->angleX;
            unit->angle.vz = tri->angleZ;
            return i;
        }
    }

    return -1;
}

// The number if the point is in the triangle, otherwise -1.
static inline s16 CondorCheckNavTri(s16 index, s16 x, s16 y) {
    s16 mapX = x + 0x4000;
    s16 mapY = y + 0x4000;
    CondorNavTri* tri = &g_CondorNavTris[index];

    if (mapX < tri->minX) {
        return -1;
    }
    if (mapX > tri->maxX) {
        return -1;
    }
    if (mapY < tri->minY) {
        return -1;
    }
    if (mapY > tri->maxY) {
        return -1;
    }
    if (CondorPointInTri(tri, x, y) != 0) {
        return -1;
    }
    return index;
}

// Looks in the neighbors of the last triangle first.
s16 CondorFindNeighborNav(CondorUnit* unit) {
    s16 res;

    res = CondorCheckNavTri(g_CondorNavTris[unit->navTri].neighbors[0], unit->view.vx, unit->view.vy);
    if (res != -1) {
        return res;
    }
    res = CondorCheckNavTri(g_CondorNavTris[unit->navTri].neighbors[1], unit->view.vx, unit->view.vy);
    if (res != -1) {
        return res;
    }
    res = CondorCheckNavTri(g_CondorNavTris[unit->navTri].neighbors[2], unit->view.vx, unit->view.vy);
    if (res != -1) {
        return res;
    }
    return CondorFindNav(unit);
}

// Which side of the triangle under a unit is the edge of the ground, 0 for none.
static inline s16 CondorFindEdge(CondorNavTri* tri) {
    if (tri->neighbors[0] == -1) {
        return 1;
    }
    if (tri->neighbors[1] == -1) {
        return 2;
    }
    if (tri->neighbors[2] == -1) {
        return 3;
    }
    return 0;
}

// Turns a unit that meets the edge of the ground so that it walks along it.
s16 CondorSlideAlongEdge(CondorUnit* unit) {
    SVECTOR now; // never read, like the next one
    SVECTOR before;
    CondorNavTri* tri;
    s16 edge;
    s16 side;
    s16 angle;

    tri = &g_CondorNavTris[unit->navTri];
    now.vx = unit->view.vx;
    now.vy = unit->view.vy;
    now.vz = 0;
    before.vx = g_CondorPrevView.vx;
    before.vy = g_CondorPrevView.vy;
    before.vz = 0;
    edge = CondorFindEdge(tri);
    switch (edge) {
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
    angle = CondorDirToAngle(&unit->vel) & 0xFFF;
    angle = 0x1000 - angle;
    angle += side;
    angle = (angle + 0x400) & 0xFFF;
    if (angle >= 0x800) {
        side = ((side + 0x800) & 0xFFF) - 0x40;
    } else {
        side += 0x40;
    }
    CondorAngleToVector(side);
    unit->vel.vx = g_CondorLineStepX;
    unit->vel.vy = g_CondorLineStepY;
    return 1;
}
