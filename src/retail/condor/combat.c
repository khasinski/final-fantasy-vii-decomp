//! PSYQ=3.3
#include "combat.h"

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
            target->flags |= 0x10;
            if (target->hitTimer == 0) {
                target->hitTimer = 40;
            }
            target->stepTimer = 0;
            target->damage = CondorCalcDamage(weapon, target);
            CondorApplyDamage(target);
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
