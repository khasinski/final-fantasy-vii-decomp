//! PSYQ=3.3
#include "condor.h"

// The last three units are the cursor and the two arrows.
void CondorInitMarkers(void) {
    CondorPoint point;
    CondorUnit* unit;

    unit = &g_CondorUnits[69];
    g_CondorSpawnBuf->time = g_CondorSpawnBuf->path = 0;
    g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
    point.x = point.y = point.z = 0;
    g_CondorSpawnBuf->type = CONDOR_POINTER;
    CondorInitUnit(unit, g_CondorSpawnBuf, 69, &point);

    unit--;
    g_CondorSpawnBuf->type = CONDOR_AIM_MARK;
    CondorInitUnit(unit, g_CondorSpawnBuf, 68, &point);
    unit->frame = 0;
    CondorBuildUnitMesh(unit, 1);

    unit--;
    g_CondorSpawnBuf->type = CONDOR_AIM_MARK;
    CondorInitUnit(unit, g_CondorSpawnBuf, 67, &point);
    g_CondorUnits[67].frame = 1;
    CondorBuildUnitMesh(unit, 2);

    g_CondorUnits[69].view.vx = 0x400;
    g_CondorUnits[69].pos.vx = 0x400;
    g_CondorUnits[69].angle.vx = 0;
    g_CondorUnits[69].angle.vy = 0;
    g_CondorUnits[69].angle.vz = 0;

    g_CondorUnits[68].view.vx = 0x400;
    g_CondorUnits[68].pos.vx = 0x400;
    g_CondorUnits[68].angle.vx = 0;
    g_CondorUnits[68].angle.vy = 0;
    g_CondorUnits[68].angle.vz = 0;

    g_CondorUnits[67].view.vx = 0x400;
    g_CondorUnits[67].pos.vx = 0x400;
    g_CondorUnits[67].angle.vx = 0;
    g_CondorUnits[67].angle.vy = 0;
    g_CondorUnits[67].angle.vz = 0;
}
