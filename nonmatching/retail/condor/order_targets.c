//! PSYQ=3.3
#include "condor.h"

// Lists the soldiers around a point of the map and returns the closest one.
s16 CondorFindOrderTargets(CondorPoint* point) {
    CondorUnit* unit;
    s16 i;
    s16 best;
    s16 bestDist;
    s16 x;
    s16 y;
    s16 unitX;
    s16 unitY;
    s16 dx;
    s16 dy;

    best = -1;
    bestDist = 0x4000;
    x = point->x;
    y = point->y;
    g_CondorHitCount = 0;
    unit = g_CondorUnits;
    for (i = 0; i < CONDOR_FIGHTERS; unit++, i++) {
        if (unit->flags != 0 && unit->deadTimer == 0) {
            unitX = unit->pos.vx;
            if (unitX > x - 13 && unitX < x + 13) {
                unitY = unit->pos.vy;
                if (unitY > y - 10 && unitY < y + 14) {
                    dx = unitX - x;
                    g_CondorHits[g_CondorHitCount].index = 1;
                    g_CondorHits[g_CondorHitCount].unit = unit;
                    g_CondorHitCount++;
                    if (dx < 0) {
                        dx = -dx;
                    }
                    dy = unitY - y;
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
