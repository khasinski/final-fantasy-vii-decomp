//! PSYQ=3.3
#include "condor.h"

// Lists the soldiers around a point of the map and returns the closest one.
// Left: x + 13 and y + 14 are taken from the copies instead of x and y. The two vectors are only here
// for the size of the stack frame.
s16 CondorFindOrderTargets(CondorPoint* point) {
    SVECTOR unused[2];
    CondorUnit* unit;
    s16 i;
    s16 best;
    s16 bestDist;
    s32 x;
    s32 y;
    s32 centerX;
    s32 centerY;
    s16 unitX;
    s16 unitY;
    s16 dx;
    s16 dy;

    unit = g_CondorUnits;
    best = -1;
    bestDist = 0x4000;
    x = point->x;
    y = point->y;
    g_CondorHitCount = 0;
    centerX = x;
    centerY = y;
    for (i = 0; i < CONDOR_FIGHTERS; unit++, i++) {
        if (unit->flags != 0 && unit->deadTimer == 0) {
            unitX = unit->pos.vx;
            if (unitX > x - 13 && unitX < (s16)x + 13) {
                unitY = unit->pos.vy;
                if (unitY > y - 10 && unitY < (s16)y + 14) {
                    dx = unitX - centerX;
                    g_CondorHits[g_CondorHitCount].index = 1;
                    g_CondorHits[g_CondorHitCount].unit = unit;
                    g_CondorHitCount++;
                    if (dx < 0) {
                        dx = -dx;
                    }
                    dy = unitY - centerY;
                    if (dy < 0) {
                        dy = -dy;
                    }
                    if (dx > dy) {
                        dx = dy;
                    }
                    if (dx < bestDist) {
                        bestDist = dx;
                        best = i;
                    }
                }
            }
        }
    }
    return best;
}
