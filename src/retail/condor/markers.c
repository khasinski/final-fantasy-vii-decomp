//! PSYQ=3.3
#include "angle.h"
#include "line.h"
#include "spawn.h"

// The things that are shown beside the units.

static inline void CondorMoveArrow(CondorUnit* arrow, CondorUnit* unit) {
    arrow->pos.vx = unit->pos.vx;
    arrow->pos.vy = unit->pos.vy;
    arrow->pos.vz = unit->pos.vz;
    arrow->view.vx = unit->view.vx;
    arrow->view.vy = unit->view.vy;
    arrow->view.vz = unit->view.vz;
}

// Puts the arrow over the current unit, and the arrow for its aim or its range beside it.
void CondorPlaceArrows(void) {
    CondorUnit* arrow;
    CondorUnit* unit;
    s32 dir;

    if (g_CondorCurUnit != -1) {
        arrow = &g_CondorUnits[CONDOR_ARROW];
        unit = &g_CondorUnits[g_CondorCurUnit];
        CondorMoveArrow(arrow, unit);
        dir = unit->dir;
        arrow->pos.vz -= 10;
        arrow->view.vz -= 10;
        arrow->dir = dir;
        arrow->view.vy -= g_CondorUnitTops[unit->type];
        arrow->angle.vx = 0;
        arrow->angle.vy = 0;
        arrow->angle.vz = dir;
        arrow->aimDir = 0;
        if (g_CondorSubMode == CONDOR_MODE_BATTLE) {
            CondorTurnStep(dir, 100);
            arrow->targetX = arrow->pos.vx + g_CondorLineStepX;
            arrow->targetY = arrow->pos.vy + g_CondorLineStepY;
            CondorStartLine(arrow->pos.vx, arrow->pos.vy, arrow->targetX, arrow->targetY);
            arrow->vel.vx = g_CondorLineStepX;
            arrow->vel.vy = g_CondorLineStepY;
        }
    } else {
        g_CondorUnits[CONDOR_ARROW].pos.vx = g_CondorUnits[CONDOR_ARROW].view.vx = 0x400;
        g_CondorUnits[CONDOR_ARROW].angle.vx = 0;
        g_CondorUnits[CONDOR_ARROW].angle.vy = 0;
        g_CondorUnits[CONDOR_ARROW].angle.vz = 0;
        g_CondorUnits[CONDOR_PATH_MARK].pos.vx = g_CondorUnits[CONDOR_PATH_MARK].view.vx = 0x400;
        g_CondorUnits[CONDOR_PATH_MARK].angle.vx = 0;
        g_CondorUnits[CONDOR_PATH_MARK].angle.vy = 0;
        g_CondorUnits[CONDOR_PATH_MARK].angle.vz = 0;
        g_CondorUnits[CONDOR_LANDING_MARK].pos.vx = g_CondorUnits[CONDOR_LANDING_MARK].view.vx = 0x400;
        g_CondorUnits[CONDOR_LANDING_MARK].angle.vx = 0;
        g_CondorUnits[CONDOR_LANDING_MARK].angle.vy = 0;
        g_CondorUnits[CONDOR_LANDING_MARK].angle.vz = 0;
    }

    if (g_CondorSubMode == CONDOR_MODE_PLACE || g_CondorSubMode == CONDOR_MODE_TURN) {
        unit = &g_CondorUnits[g_CondorCurUnit];
        switch (unit->type) {
        case CONDOR_STONER:
            arrow = &g_CondorUnits[CONDOR_PATH_MARK];
            arrow->frame = 0;
            CondorBuildUnitMesh(arrow, 1);
            g_CondorUnits[CONDOR_PATH_MARK].scale.vz = g_CondorScreenDist / (u16)g_CondorScaleDivisor;
            break;
        case CONDOR_TRISTONER:
            arrow = &g_CondorUnits[CONDOR_PATH_MARK];
            arrow->frame = 0;
            CondorBuildUnitMesh(arrow, 1);
            g_CondorUnits[CONDOR_PATH_MARK].scale.vz = g_CondorScreenDist / (u16)g_CondorScaleDivisor * 100 / 75;
            break;
        case CONDOR_FIRE_CATAPULT:
        default:
            arrow = &g_CondorUnits[CONDOR_LANDING_MARK];
            arrow->frame = 1;
            CondorBuildUnitMesh(arrow, 2);
            break;
        }
        CondorMoveArrow(arrow, unit);
        arrow->dir = unit->dir;
        arrow->pos.vz -= 10;
        arrow->view.vz -= 10;
        arrow->angle.vy = 0;
        arrow->angle.vz = 0;
        arrow->aimDir = 0;
        arrow->angle.vx = 0x400;
        if (arrow - g_CondorUnits == CONDOR_PATH_MARK) {
            arrow->angle.vy = unit->dir;
        } else {
            CondorTurnStep(unit->aimDir, g_CondorRangeRadius);
            arrow->view.vx = unit->view.vx + g_CondorLineStepX;
            arrow->view.vy = unit->view.vy + g_CondorLineStepY - 40;
            if (unit->type == CONDOR_FIRE_CATAPULT) {
                arrow->scale.vx = g_CondorScreenDist / (u16)g_CondorScaleDivisor * 2;
            } else {
                arrow->scale.vx = g_CondorScreenDist / (u16)g_CondorScaleDivisor;
            }
        }
    }
}

// Sets up the arrow over the current unit and the two marks for the aim of a machine.
void CondorInitMarkers(void) {
    CondorPoint point;
    CondorUnit* unit;

    unit = &g_CondorUnits[CONDOR_ARROW];
    g_CondorSpawnBuf->time = g_CondorSpawnBuf->path = 0;
    g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
    point.x = point.y = point.z = 0;
    g_CondorSpawnBuf->type = CONDOR_POINTER;
    CondorInitUnit(unit, g_CondorSpawnBuf, CONDOR_ARROW, &point);

    unit--;
    g_CondorSpawnBuf->type = CONDOR_AIM_MARK;
    CondorInitUnit(unit, g_CondorSpawnBuf, CONDOR_PATH_MARK, &point);
    unit->frame = 0;
    CondorBuildUnitMesh(unit, 1);

    unit--;
    g_CondorSpawnBuf->type = CONDOR_AIM_MARK;
    CondorInitUnit(unit, g_CondorSpawnBuf, CONDOR_LANDING_MARK, &point);
    g_CondorUnits[CONDOR_LANDING_MARK].frame = 1;
    CondorBuildUnitMesh(unit, 2);

    g_CondorUnits[CONDOR_ARROW].view.vx = 0x400;
    g_CondorUnits[CONDOR_ARROW].pos.vx = 0x400;
    g_CondorUnits[CONDOR_ARROW].angle.vx = 0;
    g_CondorUnits[CONDOR_ARROW].angle.vy = 0;
    g_CondorUnits[CONDOR_ARROW].angle.vz = 0;

    g_CondorUnits[CONDOR_PATH_MARK].view.vx = 0x400;
    g_CondorUnits[CONDOR_PATH_MARK].pos.vx = 0x400;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vx = 0;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vy = 0;
    g_CondorUnits[CONDOR_PATH_MARK].angle.vz = 0;

    g_CondorUnits[CONDOR_LANDING_MARK].view.vx = 0x400;
    g_CondorUnits[CONDOR_LANDING_MARK].pos.vx = 0x400;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vx = 0;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vy = 0;
    g_CondorUnits[CONDOR_LANDING_MARK].angle.vz = 0;
}

// Shows something, such as the mark of a blow, where a unit is. The result is the number of its
// unit, -1 when there is no place for one.
s16 CondorSpawnMark(CondorUnit* owner, s16 type) {
    u16 slot;
    CondorPoint point;
    CondorUnit* unit;

    slot = CondorFindFreeProjectile();
    if (slot != 0xFFFF) {
        g_CondorSpawnBuf->type = type;
        g_CondorSpawnBuf->time = g_CondorSpawnBuf->path = 0;
        g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
        point.x = g_CondorSpawnBuf->x;
        point.y = g_CondorSpawnBuf->y;
        unit = &g_CondorUnits[slot];
        CondorInitUnit(unit, g_CondorSpawnBuf, slot, &point);
        unit->pos.vx = owner->pos.vx;
        unit->pos.vy = owner->pos.vy;
        unit->pos.vz = owner->pos.vz;
        unit->view.vx = owner->view.vx;
        unit->view.vy = owner->view.vy;
        unit->view.vz = owner->view.vz;
        unit->dir = owner->dir;
        return slot;
    }
    return -1;
}
