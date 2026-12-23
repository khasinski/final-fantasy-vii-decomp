//! PSYQ=3.3
#include "line.h"
#include "nav.h"

// Sends a unit to its target, or an enemy back to its path.
void CondorResumeMove(CondorUnit* unit) {
    if (unit->type >= CONDOR_ENEMY) {
        if (unit->pathPos & 0xFF) {
            unit->pathPos--;
        }
        CondorAdvancePath(unit);
    } else {
        setVector(&unit->vel, 0, 0, 0);
        if (unit->targetX | unit->targetY) {
            CondorStartLine(unit->pos.vx, unit->pos.vy, unit->targetX, unit->targetY);
            unit->vel.vx = g_CondorLineStepX;
            unit->vel.vy = g_CondorLineStepY;
        }
        unit->dir = CondorDirToAngle(&unit->vel);
    }
    unit->flags &= 0xFF & ~CONDOR_UNIT_ASIDE;
}

static inline void CondorSavePlace(CondorUnit* unit) {
    g_CondorPrevFracX = unit->fracX;
    g_CondorPrevFracY = unit->fracY;
    setVector(&g_CondorPrevPos, unit->pos.vx, unit->pos.vy, unit->pos.vz);
    setVector(&g_CondorPrevView, unit->view.vx, unit->view.vy, unit->view.vz);
}

static inline void CondorRestorePlace(CondorUnit* unit) {
    unit->fracX = g_CondorPrevFracX;
    unit->fracY = g_CondorPrevFracY;
    setVector(&unit->pos, g_CondorPrevPos.vx, g_CondorPrevPos.vy, g_CondorPrevPos.vz);
    setVector(&unit->view, g_CondorPrevView.vx, g_CondorPrevView.vy, g_CondorPrevView.vz);
}

void CondorChooseUnitAction(CondorUnit* unit, s32 index) {
    s32 unused[4]; // the frame of the original has room for them

    CondorSavePlace(unit);
    if (unit->owner == CONDOR_NO_UNIT) {
        switch (unit->aiType) {
        case 0:
            break;
        case CONDOR_AI_FIGHT:
            CondorUpdateFighterUnit(unit);
            break;
        case CONDOR_AI_SHOOT:
            CondorUpdateShooterUnit(unit);
            break;
        case CONDOR_AI_ROLL:
        case CONDOR_AI_LOB:
            CondorUpdateMachineUnit(unit);
            break;
        case CONDOR_AI_REPAIR:
            CondorUpdateRepairerUnit(unit);
            break;
        case CONDOR_AI_WORK:
            CondorUpdateWorkerUnit(unit);
            break;
        case CONDOR_AI_ENEMY:
            CondorUpdateEnemyUnit(unit);
            break;
        }
    } else {
        unit->animFlags &= 0xFF & ~CONDOR_FIGHTS;
    }
}

// Tries a step to the side. The result is the triangle there, -1 for none.
static inline s16 CondorTrySide(CondorUnit* unit, s32 turn) {
    CondorRestorePlace(unit);
    CondorAngleToVector((unit->dir + turn) & 0xFFF);
    unit->vel.vx = g_CondorLineStepX;
    unit->vel.vy = g_CondorLineStepY;
    CondorApplyVelocity(unit);
    CondorApplyVelocity(unit);
    return CondorFindNeighborNav(unit);
}

// Tries both sides, further and further from the way that it goes. The result is the triangle that it
// found, 0 for none.
s16 CondorTurnAside(CondorUnit* unit) {
    s16 tri;

    tri = CondorTrySide(unit, -0x80);
    if (tri != -1) {
        return tri;
    }
    tri = CondorTrySide(unit, 0x80);
    if (tri != -1) {
        return tri;
    }
    tri = CondorTrySide(unit, -0x420);
    if (tri != -1) {
        return tri;
    }
    tri = CondorTrySide(unit, 0x420);
    if (tri != -1) {
        return tri;
    }
    tri = CondorTrySide(unit, -0x720);
    if (tri != -1) {
        return tri;
    }
    tri = CondorTrySide(unit, 0x720);
    if (tri != -1) {
        return tri;
    }
    return 0;
}

// Goes on past the triangle that the unit is in, or along the edge of the ground.
void CondorGoAround(CondorUnit* unit) {
    s16 next;

    CondorApplyVelocity(unit);
    CondorApplyVelocity(unit);
    next = CondorFindNeighborNav(unit);
    if (next != -1) {
        unit->navTri = next;
        CondorStandOn(unit);
        CondorRestorePlace(unit);
        CondorApplyVelocity(unit);
    } else {
        unit->flags |= CONDOR_UNIT_OFF_GROUND;
        CondorRestorePlace(unit);
        if (!CondorSlideAlongEdge(unit) && !CondorTurnAside(unit)) {
            CondorRestorePlace(unit);
        } else {
            CondorApplyVelocity(unit);
        }
    }
}
