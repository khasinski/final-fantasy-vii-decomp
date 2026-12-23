#ifndef CONDOR_SPAWN_H
#define CONDOR_SPAWN_H

#include "condor.h"

// Puts something where a unit is.
static inline void CondorCopyPlace(CondorUnit* unit, CondorUnit* owner) {
    setVector(&unit->pos, owner->pos.vx, owner->pos.vy, owner->pos.vz);
    setVector(&unit->view, owner->view.vx, owner->view.vy, owner->view.vz);
}

// Sets up g_CondorSpawnBuf for something without a place or a time of its own.
static inline void CondorClearSpawn(CondorPoint* point) {
    g_CondorSpawnBuf->time = g_CondorSpawnBuf->path = 0;
    g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
    point->x = g_CondorSpawnBuf->x;
    point->y = g_CondorSpawnBuf->y;
}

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
