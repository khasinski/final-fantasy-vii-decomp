//! PSYQ=3.3
#include "notice.h"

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
    if (CondorPointInTri(tri, x, y) != 0) {
        return -1;
    }
    return index;
}

static inline void CondorStandOn(CondorUnit* unit) {
    CondorNavTri* tri;

    tri = &g_CondorNavTris[unit->navTri];
    unit->angle.vx = tri->angleX;
    unit->angle.vz = tri->angleZ;
    unit->view.vz = g_CondorScreenDist;
}

// Follows the triangles of the ground and looks if the unit is where it was going.
void CondorStepUnitMove(CondorUnit* unit) {
    s16 tri;

    tri = CondorCheckNav(unit->navTri, unit->view.vx, unit->view.vy);
    if (unit->flags & CONDOR_UNIT_OFF_GROUND) {
        if (tri != unit->navTri) {
            tri = CondorFindNeighborNav(unit);
            if (tri != -1) {
                unit->navTri = tri;
                CondorStandOn(unit);
            } else {
                CondorGoAround(unit);
            }
        } else {
            CondorInitUnitMove(unit);
            CondorApplyVelocity(unit);
            tri = CondorFindNeighborNav(unit);
            if (tri != -1) {
                unit->navTri = tri;
                CondorStandOn(unit);
                unit->flags &= 0xFF & ~CONDOR_UNIT_OFF_GROUND;
            } else {
                CondorGoAround(unit);
            }
        }
    } else if (tri != unit->navTri) {
        tri = CondorFindNeighborNav(unit);
        if (tri != -1) {
            unit->navTri = tri;
            CondorStandOn(unit);
        } else {
            CondorGoAround(unit);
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
        if (unit->type >= CONDOR_ENEMY) {
            CondorAdvancePath(unit);
        } else {
            unit->state = CONDOR_STANDS;
            unit->vel.vx = 0;
            unit->vel.vy = 0;
            unit->vel.vz = 0;
            unit->animFlags &= 0xFF & ~CONDOR_MOVES;
            if (g_CondorCurUnit == -1) {
                g_CondorCurUnit = unit - g_CondorUnits;
                CondorDrawUnitHpText();
                g_CondorCurUnit = -1;
            }
            CondorShowNotice(CONDOR_NOTICE_ARRIVED, 3, unit - g_CondorUnits);
        }
    }
}

void CondorUpdateUnitMove(CondorUnit* unit) {
    if ((u16)unit->vel.vx | (u16)unit->vel.vy) {
        CondorApplyVelocity(unit);
        CondorStepUnitMove(unit);
    }
}

// Moves a unit by its velocity, in 1/256 of a pixel.
void CondorApplyVelocity(CondorUnit* unit) {
    u16 step;

    step = unit->vel.vx + unit->fracX;
    unit->fracX = step;
    step >>= 8;
    if (step != 0) {
        if (step >= 0x80) {
            step |= 0xFF00;
        }
        unit->pos.vx += step;
        unit->view.vx += step;
    }
    step = unit->vel.vy + unit->fracY;
    unit->fracY = step;
    step >>= 8;
    if (step != 0) {
        if (step >= 0x80) {
            step |= 0xFF00;
        }
        unit->pos.vy += step;
        unit->view.vy += step;
    }
}
