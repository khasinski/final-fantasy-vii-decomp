//! PSYQ=3.3
#include "condor.h"

// Placing a soldier and turning it.

// The result is 1 if there is no room at the cursor.
s32 CondorSpawnAllyUnit(u8 type) {
    CondorPoint point;
    s32 i;
    u16 slot;
    CondorUnit* unit;
    CondorUnit* shown;
    s32 count;
    s16 range;

    slot = CondorFindFreeUnit(0, CONDOR_ALLIES);
    if (slot != 0xFFFF) {
        g_CondorSubMode = 8;
        g_CondorPlacedSlot = slot;
        g_CondorSpawnBuf->type = type;
        g_CondorSpawnBuf->pad3 = 0;
        g_CondorSpawnBuf->time = 0;
        point.z = 40;
        point.x = g_CondorCursor.x;
        point.y = 0x400 - g_CondorCursor.y;
        unit = &g_CondorUnits[slot];
        if (CondorInitUnit(unit, g_CondorSpawnBuf, slot, &point) == 1) {
            CondorPlayMenuSound(3);
            unit->flags = 0;
            g_CondorSubMode = 0;
            return 1;
        }
        CondorPlayMenuSound(1);
        unit->vel.vx = unit->vel.vy = 0;
        g_CondorFunds -= g_CondorUnitCost;
        g_CondorAllyCount++;
        CondorNumberUnit(unit);
        g_CondorCurUnit = slot;
        CondorDrawUnitHpText();
    }

    if (unit->aiType == 3 || unit->aiType == 4) {
        g_CondorSubMode = 8;
        range = unit->range;
        g_CondorAimAngle = 0x200;
        g_CondorCamStep = 0;
        g_CondorRangeRadius = range;
    } else {
        shown = &g_CondorUnits[CONDOR_RING];
        count = g_CondorPreviewCount;
        CondorStartPhase(1);
        g_CondorPauseFlag = 0;
        for (i = 0; i < count; i++, shown++) {
            shown->flags = 0;
        }
        if (g_CondorBattleState == 1) {
            g_CondorUploadIconId = 12;
        }
        g_CondorSubMode = 0;
    }
    return 0;
}

// Left and right turn the unit, a quarter of the circle at the most.
static inline void CondorTurnAim(CondorUnit* unit) {
    s16 angle;

    if (g_CondorPadHeld & 0x8000) {
        g_CondorAimAngle -= 32;
        if (g_CondorAimAngle < 0) {
            g_CondorAimAngle = 0;
        }
    }
    if (g_CondorPadHeld & 0x2000) {
        g_CondorAimAngle += 32;
        if (g_CondorAimAngle > 0x400) {
            g_CondorAimAngle = 0x400;
        }
    }
    angle = g_CondorAimAngle - 0x200;
    unit->dir = angle;
    unit->aimDir = angle;
    g_CondorPreviewAngle = angle;
}

static inline void CondorEndAim(void) {
    CondorStartPhase(1);
    g_CondorSubMode = 0;
    g_CondorPauseFlag = 0;
}

// Turns a soldier that was just placed. Circle takes it back, with its cost.
void CondorUpdatePlaceAim(void) {
    CondorUnit* unit;
    u16 type;
    s16 serial;

    unit = &g_CondorUnits[g_CondorCurUnit];
    CondorTurnAim(unit);
    if (g_CondorPadPressed & 0x20) {
        CondorPlayMenuSound(1);
        CondorEndAim();
    }
    if (g_CondorPadPressed & 0x40) {
        CondorPlayMenuSound(4);
        CondorEndAim();
        g_CondorFunds += g_CondorUnitCost;
        g_CondorUnits[g_CondorCurUnit].flags = 0;
        g_CondorAllyCount--;
        type = unit->type;
        serial = g_CondorUnitSerials[type];
        serial--;
        if (serial == 0) {
            serial = 99;
        }
        g_CondorUnitSerials[type] = serial;
        CondorUpdateUnitCounts();
    }
}

// Turns a soldier that stands there already.
void CondorUpdateRotateAim(void) {
    CondorUnit* unit;
    u16 angle;

    unit = &g_CondorUnits[g_CondorCurUnit];
    CondorTurnAim(unit);
    if (g_CondorPadPressed & 0x20) {
        CondorPlayMenuSound(1);
        CondorEndAim();
        unit->range = g_CondorRangeRadius;
        CondorLeaveUnit();
    }
    if (g_CondorPadPressed & 0x40) {
        CondorPlayMenuSound(4);
        angle = g_CondorCamAngle0;
        CondorEndAim();
        CondorLeaveUnit();
        unit->dir = angle;
        unit->aimDir = angle;
    }
}

void CondorRemoveSelectedUnit(void) {
    g_CondorUnits[g_CondorCurUnit].deadTimer = 0xFF;
    g_CondorAllyCount--;
    CondorUpdateUnitCounts();
}
