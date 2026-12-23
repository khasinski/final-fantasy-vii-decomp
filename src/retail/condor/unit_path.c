//! PSYQ=3.3
#include "line.h"

// The first half-words of the file are the places of its parts. This one lists the paths of the
// enemies, and a path lists points of the map in sixteenths, x in the low byte.
#define CONDOR_PATHS (CONDOR_DATA + 4)
#define CONDOR_PATH_END 0xFF

// Sends an enemy to the next point of its path. A soldier stands and looks up.
void CondorAdvancePath(CondorUnit* unit) {
    u8* data;
    u16* place;
    u16 point;

    unit->fracX = 0;
    unit->fracY = 0;
    unit->vel.vx = 0;
    unit->vel.vy = 0;
    unit->vel.vz = 0;
    if (unit->type < CONDOR_ENEMY) {
        unit->vel.vy = 0x100;
        unit->targetX = 0;
        unit->targetY = 0;
        unit->pathPos = 0;
        unit->dir = CondorDirToAngle(&unit->vel);
    } else {
        data = (u8*)CONDOR_DATA;
        place = (u16*)(data + *(u16*)CONDOR_PATHS);
        place += unit->pathPos >> 8;
        place = (u16*)(data + *place);
        place += unit->pathPos & 0xFF;
        point = *place;
        if ((point & 0xFF) != CONDOR_PATH_END) {
            unit->pathPos++;
            unit->targetX = (point & 0xFF) << 4;
            unit->targetY = 0x400 - ((point >> 8) << 4);
            CondorStartLine(unit->pos.vx, unit->pos.vy, unit->targetX, unit->targetY);
            unit->vel.vx = g_CondorLineStepX;
            unit->vel.vy = g_CondorLineStepY;
            unit->dir = CondorDirToAngle(&unit->vel);
        } else {
            unit->dir = 0x800;
            unit->animFlags &= 0xFF & ~CONDOR_MOVES;
        }
    }
    unit->flash = 0;
    unit->aimDir = 0;
}
