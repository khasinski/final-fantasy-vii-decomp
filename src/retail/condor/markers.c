//! PSYQ=3.3
#include "condor.h"

// The last three units are the cursor and the two arrows.
void CondorInitMarkers(void) {
    CondorPoint point;
    CondorUnit* unit;

    unit = &g_CondorUnits[69];
    g_CondorSpawnBuf->time = g_CondorSpawnBuf->pad3 = 0;
    g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
    point.x = point.y = point.z = 0;
    g_CondorSpawnBuf->type = 26;
    CondorInitUnit(unit, g_CondorSpawnBuf, 69, &point);

    unit--;
    g_CondorSpawnBuf->type = 27;
    CondorInitUnit(unit, g_CondorSpawnBuf, 68, &point);
    unit->frame = 0;
    CondorBuildUnitMesh(unit, 1);

    unit--;
    g_CondorSpawnBuf->type = 27;
    CondorInitUnit(unit, g_CondorSpawnBuf, 67, &point);
    g_CondorUnits[67].frame = 1;
    CondorBuildUnitMesh(unit, 2);

    g_CondorUnits[69].view.vx = 0x400;
    g_CondorUnits[69].pos.vx = 0x400;
    g_CondorUnits[69].lift = 0;
    g_CondorUnits[69].pad62 = 0;
    g_CondorUnits[69].pad64 = 0;

    g_CondorUnits[68].view.vx = 0x400;
    g_CondorUnits[68].pos.vx = 0x400;
    g_CondorUnits[68].lift = 0;
    g_CondorUnits[68].pad62 = 0;
    g_CondorUnits[68].pad64 = 0;

    g_CondorUnits[67].view.vx = 0x400;
    g_CondorUnits[67].pos.vx = 0x400;
    g_CondorUnits[67].lift = 0;
    g_CondorUnits[67].pad62 = 0;
    g_CondorUnits[67].pad64 = 0;
}

#define CONDOR_SOUND_FILE 0x80188000

void CondorStartDefeat(void) {
    u32 offset;
    u32 offset2;
    u8* file;

    CondorStopBattleSfx();
    g_CondorUploadIconId = 7;
    if (g_CondorStageId == 6) {
        file = (u8*)CONDOR_SOUND_FILE;
        offset = *(u32*)(CONDOR_SOUND_FILE + 8);
        if (offset & 3) {
            offset &= ~3;
            offset += 4;
        }
        g_CondorSoundCmd = 0x10;
        g_CondorSoundParam1 = (s32)(file + offset);
    } else {
        offset2 = *(u32*)(CONDOR_SOUND_FILE + 16);
        if (offset2 & 3) {
            offset2 &= ~3;
            offset2 += 4;
        }
        g_CondorSoundCmd = 0x10;
        g_CondorSoundParam1 = CONDOR_SOUND_FILE + offset2;
    }
    AkaoExec();
    g_CondorSubMode = 11;
}
