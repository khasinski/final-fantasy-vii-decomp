//! PSYQ=3.3
#include "condor.h"

void CondorUpdateShooterUnit(CondorUnit* unit);
void CondorUpdateEnemyUnit(CondorUnit* unit);
s16 CondorFindNeighborNav(CondorUnit* unit);
s16 CondorSlideAlongEdge(CondorUnit* unit);

static inline void CondorSavePlace(CondorUnit* unit) {
    g_CondorPrevFracX = unit->fracX;
    g_CondorPrevFracY = unit->fracY;
    g_CondorPrevPos.vx = unit->pos.vx;
    g_CondorPrevPos.vy = unit->pos.vy;
    g_CondorPrevPos.vz = unit->pos.vz;
    g_CondorPrevView.vx = unit->view.vx;
    g_CondorPrevView.vy = unit->view.vy;
    g_CondorPrevView.vz = unit->view.vz;
}

static inline void CondorRestorePlace(CondorUnit* unit) {
    unit->fracX = g_CondorPrevFracX;
    unit->fracY = g_CondorPrevFracY;
    unit->pos.vx = g_CondorPrevPos.vx;
    unit->pos.vy = g_CondorPrevPos.vy;
    unit->pos.vz = g_CondorPrevPos.vz;
    unit->view.vx = g_CondorPrevView.vx;
    unit->view.vy = g_CondorPrevView.vy;
    unit->view.vz = g_CondorPrevView.vz;
}

void CondorChooseUnitAction(CondorUnit* unit, s32 index) {
    s32 unused[4];

    CondorSavePlace(unit);
    if (unit->owner == 0xFF) {
        switch (unit->aiType) {
        case 0:
            break;
        case 1:
            CondorUpdateFighterUnit(unit);
            break;
        case 2:
            CondorUpdateGuardUnit(unit);
            break;
        case 3:
        case 4:
            CondorUpdateShooterUnit(unit);
            break;
        case 5:
            CondorUpdateWaitingUnit(unit);
            break;
        case 6:
            CondorUpdateThrowerUnit(unit);
            break;
        case 7:
            CondorUpdateEnemyUnit(unit);
            break;
        }
    } else {
        unit->animFlags &= 0xFD;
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

void CondorUpdateUnitMove(CondorUnit* unit) {
    CondorNavTri* tri;
    s16 next;

    CondorApplyVelocity(unit);
    CondorApplyVelocity(unit);
    next = CondorFindNeighborNav(unit);
    if (next != -1) {
        unit->navTri = next;
        tri = &g_CondorNavTris[unit->navTri];
        unit->lift = tri->centerX;
        unit->pad64 = tri->centerY;
        unit->view.vz = g_CondorCurZ;
        CondorRestorePlace(unit);
        CondorApplyVelocity(unit);
    } else {
        unit->flags |= 0x20;
        CondorRestorePlace(unit);
        if (!CondorSlideAlongEdge(unit) && !CondorTurnAside(unit)) {
            CondorRestorePlace(unit);
        } else {
            CondorApplyVelocity(unit);
        }
    }
}
