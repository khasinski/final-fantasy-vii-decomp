//! PSYQ=3.3
#include "condor.h"

s16 CondorTryAttack(CondorUnit* unit, s32 target);

// Looks for somebody to hit from where the unit stands. The result is 1 if it hits.
s16 CondorAcquireGuardTarget(CondorUnit* unit) {
    CondorUnit reach;
    CondorUnit* target;
    s16 i;

    reach.pos.vx = unit->pos.vx;
    reach.pos.vy = unit->pos.vy;
    reach.pos.vz = unit->pos.vz;
    reach.width = reach.height = unit->range;
    if (unit - g_CondorUnits < CONDOR_ALLIES) {
        CondorFindNearestHit(&reach, CONDOR_ALLIES, CONDOR_FIGHTERS);
    } else {
        CondorFindNearestHit(&reach, 0, CONDOR_ALLIES);
    }
    if (g_CondorHitCount != 0) {
        for (i = 0; i < g_CondorHitCount; i++) {
            target = g_CondorHits[i].unit;
            if (CondorTryAttack(unit, target - g_CondorUnits) == 1) {
                unit->anim = 2;
                unit->animFlags |= 0x80;
                unit->waitTimer = unit->recoverTime;
                CondorResetUnitAnim(unit);
                return 1;
            }
        }
    }
    unit->waitTimer = unit->reloadTime;
    return 0;
}
