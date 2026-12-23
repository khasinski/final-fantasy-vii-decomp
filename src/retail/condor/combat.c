//! PSYQ=3.3
#include "combat.h"

// The timers start again even for a unit that is still hurt from the last time.
static inline void CondorHurt(CondorUnit* weapon, CondorUnit* target) {
    target->flags |= 0x10;
    if (target->hitTimer == 0) {
        target->hitTimer = 40;
    }
    target->stepTimer = 0;
    target->damage = CondorCalcDamage(weapon, target);
    CondorApplyDamage(target);
}

// Stones that roll hurt all the time, everything else only once in a while.
s16 CondorHitEnemies(CondorUnit* weapon) {
    CondorUnit* target;
    s16 i;

    CondorFindOverlaps(weapon, 20, 40);
    if (g_CondorHitCount == 0) {
        return 0;
    }
    for (i = 0; i < g_CondorHitCount; i++) {
        target = g_CondorHits[i].unit;
        switch (weapon->frame) {
        case 4:
        case 5:
            CondorHurt(weapon, target);
            return 1;
        default:
            if (!(target->flags & 0x10) && target->hitTimer == 0) {
                target->flags |= 0x10;
                target->hitTimer = 40;
                target->stepTimer = 0;
                target->damage = CondorCalcDamage(weapon, target);
                CondorApplyDamage(target);
            }
            break;
        }
    }
    return 0;
}

// Hurts the first one that it finds. The result is 1 if there was one.
s16 CondorHitAllies(CondorUnit* weapon) {
    s16 i;
    CondorUnit* target;

    CondorFindOverlaps(weapon, 0, CONDOR_ALLIES);
    if (g_CondorHitCount == 0) {
        return 0;
    }
    for (i = 0; i < g_CondorHitCount; i++) {
        target = g_CondorHits[i].unit;
        if (!(target->flags & 0x10)) {
            CondorHurt(weapon, target);
            return 1;
        }
    }
    return 0;
}
