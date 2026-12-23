//! PSYQ=3.3
#include "condor.h"

static inline u16 CondorFindFreeProjectile(void) {
    s32 i;
    CondorUnit* unit;

    unit = &g_CondorUnits[CONDOR_FIGHTERS];
    for (i = CONDOR_FIGHTERS; i < CONDOR_UNITS - 1; i++, unit++) {
        if (unit->flags == 0) {
            return i;
        }
    }
    return 0xFFFF;
}

// Shows something, such as the mark of a blow, where a unit is. The result is the number of its
// unit, -1 when there is no place for one.
s16 CondorSpawnMark(CondorUnit* owner, u8 type) {
    u16 slot;
    CondorPoint point;
    CondorUnit* unit;

    slot = CondorFindFreeProjectile();
    if (slot != 0xFFFF) {
        g_CondorSpawnBuf->type = type;
        g_CondorSpawnBuf->time = g_CondorSpawnBuf->pad3 = 0;
        g_CondorSpawnBuf->x = g_CondorSpawnBuf->y = 0;
        point.x = g_CondorSpawnBuf->x;
        point.y = g_CondorSpawnBuf->y;
        unit = &g_CondorUnits[slot];
        CondorInitUnit(unit, g_CondorSpawnBuf, slot, &point);
        unit->pos.vx = owner->pos.vx;
        unit->pos.vy = owner->pos.vy;
        unit->pos.vz = owner->pos.vz;
        unit->view.vx = owner->view.vx;
        unit->view.vy = owner->view.vy;
        unit->view.vz = owner->view.vz;
        unit->dir = owner->dir;
        return slot;
    }
    return -1;
}
