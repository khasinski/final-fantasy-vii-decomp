//! PSYQ=3.3
#include "condor.h"

static inline s16 CondorIsTooDear(s32 type) {
    CondorUnitKind* kind;
    s16 result;

    kind = (CondorUnitKind*)(CONDOR_DATA + *(u16*)CONDOR_DATA);
    kind += type;
    if ((u32)g_CondorFunds >= kind->cost) {
        return 0;
    }
    return 1;
}

// The soldiers that cost too much are blue.
static inline void CondorShowRingUnit(CondorUnit* unit) {
    unit->vel.vx = unit->vel.vy = 0;
    unit->angle.vx = unit->angle.vz = 0;
    unit->frame = 0;
    g_CondorBlueTint = CondorIsTooDear(g_CondorSpawnBuf->type);
    CondorShowUnitFrame(unit);
    g_CondorBlueTint = 0;
}

static inline void CondorPlaceInRing(CondorUnit* unit, s16 angle) {
    CondorAngleToVectorScaled(angle & 0xFFF, 140);
    unit->view.vx = g_CondorLineStepX;
    unit->view.vy = 0;
    unit->view.vz = -g_CondorLineStepY;
}

// Puts the soldiers that can be hired in a ring. The result is 1 if there is no room for one
// where the cursor is.
s16 CondorOpenRing(void) {
    CondorPoint point;
    u8 kinds0[] = {1, 2, 3, 4, 12, 13, 5, 7, 0, 0, 0};
    u8 kinds1[] = {1, 2, 3, 4, 12, 13, 5, 7, 8, 0, 0};
    u8 kinds2[] = {1, 2, 3, 4, 12, 13, 5, 6, 7, 0, 0};
    u8 kinds3[] = {1, 2, 3, 4, 12, 13, 5, 6, 7, 8, 0};
    CondorUnit* unit;
    u8* kinds;
    s16 place;
    s16 i;
    s32 count;
    s32 slot;

    switch (g_CondorUnitInit & 3) {
    case 0:
        kinds = kinds0;
        g_CondorPreviewCount = 8;
        g_CondorRingSlice = 0x1000 / 8;
        break;
    case 1:
        kinds = kinds1;
        g_CondorPreviewCount = 9;
        g_CondorRingSlice = 0x1000 / 9;
        break;
    case 2:
        kinds = kinds2;
        g_CondorPreviewCount = 9;
        g_CondorRingSlice = 0x1000 / 9;
        break;
    default:
        kinds = kinds3;
        g_CondorPreviewCount = 10;
        g_CondorRingSlice = 0x1000 / 10;
        break;
    }
    for (i = 0; i < 11; i++) {
        g_CondorRingKinds[i] = *kinds++;
    }

    g_CondorPauseFlag = 1;
    if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 > 80) {
        g_CondorPhase = 1;
    } else {
        g_CondorPhase = 3;
    }
    count = 0;
    slot = CONDOR_RING;
    g_CondorNextPhase = 2;
    g_CondorBufDirty0 = g_CondorBufDirty1 = 1;
    g_CondorCamStep = 0;
    g_CondorAimAngle = 0;
    g_CondorRingTurn = 0;
    g_CondorMarkSpin = 0;
    g_CondorSoldierSpin = 0;
    g_CondorRingInfo = 0;
    g_CondorRingSpin.vx = 0;
    g_CondorRingSpin.vy = 0;
    g_CondorRingSpin.vz = 0;
    g_CondorRingTrans.vx = 0;
    g_CondorRingTrans.vy = 0;
    g_CondorRingTrans.vz = g_CondorCurZ * 2;
    g_CondorRingAngle.vx = 0xB8;
    g_CondorRingAngle.vy = 0;
    g_CondorRingAngle.vz = 0;
    g_CondorRingScale.vx = g_CondorCurZ;
    g_CondorRingScale.vy = g_CondorCurZ;
    g_CondorRingScale.vz = g_CondorCurZ;

    unit = &g_CondorUnits[slot];
    g_CondorSpawnBuf->type = g_CondorRingKinds[g_CondorListTop];
    g_CondorSpawnBuf->pad3 = 0;
    g_CondorSpawnBuf->time = 0;
    point.x = g_CondorCursor.x;
    point.y = 0x400 - g_CondorCursor.y;
    point.z = -40;
    i = CondorInitUnit(unit, g_CondorSpawnBuf, 0x80 | CONDOR_RING, &point);
    if (i == 1) {
        g_AkaoCmd.opcode = 0x2B;
        g_CondorSoundParam1 = 0x40;
        g_CondorSoundParam2 = 3;
        AkaoExec();
        unit->flags = 0;
        return 1;
    }
    g_AkaoCmd.opcode = 0x2B;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 1;
    AkaoExec();
    CondorShowRingUnit(unit);
    g_CondorRingCenter.vx = unit->view.vx;
    g_CondorRingCenter.vy = unit->view.vy;
    g_CondorRingCenter.vz = unit->view.vz - 0x118;
    CondorPlaceInRing(unit, -(count * (u16)g_CondorRingSlice));
    slot++;
    g_CondorSubMode = 7;
    CondorUploadName(g_CondorSpawnBuf->type, g_CondorPlacedSlot + 1);
    CondorDrawKindInfo(g_CondorSpawnBuf->type);
    count++;
    unit++;
    for (i = 1; i < g_CondorPreviewCount; i++) {
        place = i + g_CondorListTop;
        if (place >= g_CondorPreviewCount) {
            place -= g_CondorPreviewCount;
        }
        g_CondorSpawnBuf->type = g_CondorRingKinds[place];
        CondorInitUnit(unit, g_CondorSpawnBuf, (u16)slot, &point);
        CondorShowRingUnit(unit);
        CondorPlaceInRing(unit, -(count * (u16)g_CondorRingSlice));
        unit++;
        slot++;
        count++;
    }
    slot = 66;
    g_CondorSpawnBuf->type = 17;
    CondorInitUnit(&g_CondorUnits[slot], g_CondorSpawnBuf, slot, &point);
    g_CondorUnits[slot].view.vx = 12;
    g_CondorUnits[slot].view.vy = 24;
    g_CondorUnits[slot].view.vz = -64;
    g_CondorUnits[slot].vel.vx = g_CondorUnits[slot].vel.vy = 0;
    g_CondorUnits[slot].angle.vx = g_CondorUnits[slot].angle.vz = 0;
    g_CondorUnits[slot].frame = 0;
    g_CondorUnits[slot].scale.vx = g_CondorUnits[slot].scale.vy = g_CondorUnits[slot].scale.vz =
        g_CondorCurZ / (u16)g_CondorMaxWait / 2;
    slot = 65;
    g_CondorSpawnBuf->type = 18;
    CondorInitUnit(&g_CondorUnits[slot], g_CondorSpawnBuf, slot, &point);
    g_CondorUnits[slot].view.vx = 34;
    g_CondorUnits[slot].view.vy = 24;
    g_CondorUnits[slot].view.vz = -64;
    g_CondorUnits[slot].vel.vx = g_CondorUnits[slot].vel.vy = 0;
    g_CondorUnits[slot].angle.vx = g_CondorUnits[slot].angle.vz = 0;
    g_CondorUnits[slot].frame = 0;
    g_CondorUnits[slot].scale.vx = g_CondorUnits[slot].scale.vy = g_CondorUnits[slot].scale.vz =
        g_CondorCurZ / (u16)g_CondorMaxWait / 2;
    slot = 64;
    g_CondorSpawnBuf->type = 19;
    CondorInitUnit(&g_CondorUnits[slot], g_CondorSpawnBuf, slot, &point);
    g_CondorUnits[slot].view.vx = 56;
    g_CondorUnits[slot].view.vy = 24;
    g_CondorUnits[slot].view.vz = -64;
    g_CondorUnits[slot].vel.vx = g_CondorUnits[slot].vel.vy = 0;
    g_CondorUnits[slot].angle.vx = g_CondorUnits[slot].angle.vz = 0;
    g_CondorUnits[slot].frame = 0;
    g_CondorUnits[slot].scale.vx = g_CondorUnits[slot].scale.vy = g_CondorUnits[slot].scale.vz =
        g_CondorCurZ / (u16)g_CondorMaxWait / 2;
    g_CondorSubMode = 7;
    return 0;
}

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
