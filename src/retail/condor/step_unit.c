//! PSYQ=3.3
#include "nav.h"
#include "notice.h"

// Follows the triangles of the ground and looks if the unit is where it was going.
void CondorStepUnitMove(CondorUnit* unit) {
    s16 tri;

    tri = CondorCheckNavTri(unit->navTri, unit->view.vx, unit->view.vy);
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
            CondorShowNotice(CONDOR_NOTICE_ARRIVED, CONDOR_TEXT_ARRIVED, unit - g_CondorUnits);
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
