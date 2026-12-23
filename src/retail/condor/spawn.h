#ifndef CONDOR_SPAWN_H
#define CONDOR_SPAWN_H

#include "condor.h"

// A free place for something thrown or shown, 0xFFFF for none.
static inline u16 CondorFindFreeProjectile(void) {
    s32 i;
    CondorUnit* unit;

    unit = &g_CondorUnits[CONDOR_FIGHTERS];
    for (i = CONDOR_FIGHTERS; i < CONDOR_UNITS - 1; i++, unit++) {
        if (unit->flags == 0) {
            return i;
        }
    }
    return CONDOR_NO_SLOT;
}

#endif
