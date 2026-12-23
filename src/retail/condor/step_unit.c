//! PSYQ=3.3
#include "open_menu.h"

s16 CondorFindNeighborNav(CondorUnit* unit);
void CondorInitUnitMove(CondorUnit* unit);

// The triangle if the place is in it, -1 if it is not.
static inline s16 CondorCheckNav(s16 index, s16 x, s16 y) {
    s16 mapX;
    s16 mapY;
    CondorNavTri* tri;

    mapX = x + 0x4000;
    mapY = y + 0x4000;
    tri = &g_CondorNavTris[index];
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
    if ((s16)CondorPointInTri(tri, x, y) != 0) {
        return -1;
    }
    return index;
}

static inline void CondorStandOn(CondorUnit* unit) {
    CondorNavTri* tri;

    tri = &g_CondorNavTris[unit->navTri];
    unit->lift = tri->centerX;
    unit->pad64 = tri->centerY;
    unit->view.vz = g_CondorCurZ;
}

// Follows the triangles of the ground and looks if the unit is where it was going.
void CondorStepUnitMove(CondorUnit* unit) {
    s16 tri;

    tri = CondorCheckNav(unit->navTri, unit->view.vx, unit->view.vy);
    if (unit->flags & 0x20) {
        if (tri != unit->navTri) {
            tri = CondorFindNeighborNav(unit);
            if (tri != -1) {
                unit->navTri = tri;
                CondorStandOn(unit);
            } else {
                CondorUpdateUnitMove(unit);
            }
        } else {
            CondorInitUnitMove(unit);
            CondorApplyVelocity(unit);
            tri = CondorFindNeighborNav(unit);
            if (tri != -1) {
                unit->navTri = tri;
                CondorStandOn(unit);
                unit->flags &= 0xDF;
            } else {
                CondorUpdateUnitMove(unit);
            }
        }
    } else if (tri != unit->navTri) {
        tri = CondorFindNeighborNav(unit);
        if (tri != -1) {
            unit->navTri = tri;
            CondorStandOn(unit);
        } else {
            CondorUpdateUnitMove(unit);
        }
    }

    if (unit->targetX == unit->pos.vx) {
        unit->vel.vx = 0;
    }
    if (unit->targetY == unit->pos.vy) {
        unit->vel.vy = 0;
    }
    if ((unit->vel.vx | unit->vel.vy) == 0) {
        unit->targetX = unit->targetY = 0;
        if (unit->type >= 16) {
            CondorAdvancePath(unit);
        } else {
            unit->state = 0;
            unit->vel.vx = 0;
            unit->vel.vy = 0;
            unit->vel.vz = 0;
            unit->animFlags &= 0xFE;
            if (g_CondorCurUnit == -1) {
                g_CondorCurUnit = unit - g_CondorUnits;
                CondorDrawUnitHpText();
                g_CondorCurUnit = -1;
            }
            CondorOpenUnitMenu(4, 3, unit - g_CondorUnits);
        }
    }
}
