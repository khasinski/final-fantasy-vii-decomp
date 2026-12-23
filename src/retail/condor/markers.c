//! PSYQ=3.3
#include "condor.h"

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
