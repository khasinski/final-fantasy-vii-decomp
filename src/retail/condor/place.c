//! PSYQ=3.3
#include "condor.h"

static inline s16 CondorIsTooDear(s32 type) {
    CondorUnitKind* kind;

    kind = CONDOR_KINDS;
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

// One of the three marks that show what the kind in front is strong against.
#define CONDOR_RING_MARK(index, kind, x)                                                           \
    slot = index;                                                                                  \
    g_CondorSpawnBuf->type = kind;                                                                 \
    CondorInitUnit(&g_CondorUnits[slot], g_CondorSpawnBuf, slot, &point);                          \
    g_CondorUnits[slot].view.vx = x;                                                               \
    g_CondorUnits[slot].view.vy = 24;                                                              \
    g_CondorUnits[slot].view.vz = -64;                                                             \
    g_CondorUnits[slot].vel.vx = g_CondorUnits[slot].vel.vy = 0;                                   \
    g_CondorUnits[slot].angle.vx = g_CondorUnits[slot].angle.vz = 0;                               \
    g_CondorUnits[slot].frame = 0;                                                                 \
    g_CondorUnits[slot].scale.vx = g_CondorUnits[slot].scale.vy = g_CondorUnits[slot].scale.vz =   \
        g_CondorScreenDist / g_CondorScaleDivisor / 2

// Puts the soldiers that can be hired in a ring. The result is 1 if there is no room for one
// where the cursor is.
s16 CondorOpenRing(void) {
    CondorPoint point;
    u8 kinds0[11] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_CATAPULT,
    };
    u8 kinds1[11] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_CATAPULT, CONDOR_FIRE_CATAPULT,
    };
    u8 kinds2[11] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_TRISTONER, CONDOR_CATAPULT,
    };
    u8 kinds3[11] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_TRISTONER, CONDOR_CATAPULT, CONDOR_FIRE_CATAPULT,
    };
    CondorUnit* unit;
    u8* kinds;
    s16 place;
    s16 i;
    s32 count;
    s32 slot;

    switch (g_CondorKindSet & 3) {
    case 0:
        kinds = kinds0;
        g_CondorRingCount = 8;
        g_CondorRingSlice = 0x1000 / 8;
        break;
    case 1:
        kinds = kinds1;
        g_CondorRingCount = 9;
        g_CondorRingSlice = 0x1000 / 9;
        break;
    case 2:
        kinds = kinds2;
        g_CondorRingCount = 9;
        g_CondorRingSlice = 0x1000 / 9;
        break;
    default:
        kinds = kinds3;
        g_CondorRingCount = 10;
        g_CondorRingSlice = 0x1000 / 10;
        break;
    }
    for (i = 0; i < 11; i++) {
        g_CondorRingKinds[i] = *kinds++;
    }

    g_CondorPauseFlag = 1;
    if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 > CONDOR_MENU_LIGHT) {
        g_CondorLight = CONDOR_LIGHT_FULL;
    } else {
        g_CondorLight = CONDOR_LIGHT_PAUSE;
    }
    count = 0;
    slot = CONDOR_RING;
    g_CondorNextLight = CONDOR_LIGHT_MENU;
    g_CondorBufDirty0 = g_CondorBufDirty1 = 1;
    g_CondorRingFront = 0;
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
    g_CondorRingTrans.vz = g_CondorScreenDist * 2;
    g_CondorRingAngle.vx = 0xB8;
    g_CondorRingAngle.vy = 0;
    g_CondorRingAngle.vz = 0;
    g_CondorRingScale.vx = g_CondorScreenDist;
    g_CondorRingScale.vy = g_CondorScreenDist;
    g_CondorRingScale.vz = g_CondorScreenDist;

    unit = &g_CondorUnits[slot];
    g_CondorSpawnBuf->type = g_CondorRingKinds[g_CondorListTop];
    g_CondorSpawnBuf->path = 0;
    g_CondorSpawnBuf->time = 0;
    point.x = g_CondorCursor.x;
    point.y = CONDOR_MAP_HEIGHT - g_CondorCursor.y;
    point.z = -40;
    i = CondorInitUnit(unit, g_CondorSpawnBuf, 0x80 | CONDOR_RING, &point);
    if (i == 1) {
        CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
        unit->flags = 0;
        return 1;
    }
    CondorPlayMenuSound(CONDOR_SOUND_OK);
    CondorShowRingUnit(unit);
    g_CondorRingCenter.vx = unit->view.vx;
    g_CondorRingCenter.vy = unit->view.vy;
    g_CondorRingCenter.vz = unit->view.vz - 0x118;
    CondorPlaceInRing(unit, -(count * (u16)g_CondorRingSlice));
    slot++;
    g_CondorSubMode = CONDOR_MODE_RING;
    CondorUploadName(g_CondorSpawnBuf->type, g_CondorPlacedSlot + 1);
    CondorDrawKindInfo(g_CondorSpawnBuf->type);
    count++;
    unit++;
    for (i = 1; i < g_CondorRingCount; i++) {
        place = i + g_CondorListTop;
        if (place >= g_CondorRingCount) {
            place -= g_CondorRingCount;
        }
        g_CondorSpawnBuf->type = g_CondorRingKinds[place];
        CondorInitUnit(unit, g_CondorSpawnBuf, (u16)slot, &point);
        CondorShowRingUnit(unit);
        CondorPlaceInRing(unit, -(count * (u16)g_CondorRingSlice));
        unit++;
        slot++;
        count++;
    }
    CONDOR_RING_MARK(CONDOR_RING_MARKS + 2, CONDOR_WYVERN, 12);
    CONDOR_RING_MARK(CONDOR_RING_MARKS + 1, CONDOR_BEAST, 34);
    CONDOR_RING_MARK(CONDOR_RING_MARKS, CONDOR_BARBARIAN, 56);
    g_CondorSubMode = CONDOR_MODE_RING;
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
    if (slot != CONDOR_NO_SLOT) {
        g_CondorSubMode = CONDOR_MODE_PLACE;
        g_CondorPlacedSlot = slot;
        g_CondorSpawnBuf->type = type;
        g_CondorSpawnBuf->path = 0;
        g_CondorSpawnBuf->time = 0;
        point.z = 40;
        point.x = g_CondorCursor.x;
        point.y = CONDOR_MAP_HEIGHT - g_CondorCursor.y;
        unit = &g_CondorUnits[slot];
        if (CondorInitUnit(unit, g_CondorSpawnBuf, slot, &point) == 1) {
            CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
            unit->flags = 0;
            g_CondorSubMode = CONDOR_MODE_BATTLE;
            return 1;
        }
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        unit->vel.vx = unit->vel.vy = 0;
        g_CondorFunds -= g_CondorUnitCost;
        g_CondorAllyCount++;
        CondorNumberUnit(unit);
        g_CondorCurUnit = slot;
        CondorDrawUnitHpText();
    }

    if (unit->aiType == CONDOR_AI_ROLL || unit->aiType == CONDOR_AI_LOB) {
        g_CondorSubMode = CONDOR_MODE_PLACE;
        range = unit->range;
        g_CondorAimAngle = 0x200;
        g_CondorRingFront = 0;
        g_CondorRangeRadius = range;
    } else {
        shown = &g_CondorUnits[CONDOR_RING];
        count = g_CondorRingCount;
        CondorChangeLight(CONDOR_LIGHT_FULL);
        g_CondorPauseFlag = 0;
        for (i = 0; i < count; i++, shown++) {
            shown->flags = 0;
        }
        if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
            g_CondorUploadTextId = CONDOR_TEXT_PLACING;
        }
        g_CondorSubMode = CONDOR_MODE_BATTLE;
    }
    return 0;
}

// Left and right turn the unit, a quarter of the circle at the most.
static inline void CondorTurnAim(CondorUnit* unit) {
    s16 angle;

    if (g_CondorPadHeld & PADLleft) {
        g_CondorAimAngle -= 32;
        if (g_CondorAimAngle < 0) {
            g_CondorAimAngle = 0;
        }
    }
    if (g_CondorPadHeld & PADLright) {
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
    CondorChangeLight(CONDOR_LIGHT_FULL);
    g_CondorSubMode = CONDOR_MODE_BATTLE;
    g_CondorPauseFlag = 0;
}

// Turns a machine that was just placed. The cross button takes it back, with its cost.
void CondorUpdatePlaceAim(void) {
    CondorUnit* unit;
    u16 type;
    s16 serial;

    unit = &g_CondorUnits[g_CondorCurUnit];
    CondorTurnAim(unit);
    if (g_CondorPadPressed & PADRright) {
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        CondorEndAim();
    }
    if (g_CondorPadPressed & PADRdown) {
        CondorPlayMenuSound(CONDOR_SOUND_BACK);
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

// Turns a machine that stands there already. The cross button turns it back.
void CondorUpdateRotateAim(void) {
    CondorUnit* unit;
    u16 angle;

    unit = &g_CondorUnits[g_CondorCurUnit];
    CondorTurnAim(unit);
    if (g_CondorPadPressed & PADRright) {
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        CondorEndAim();
        unit->range = g_CondorRangeRadius;
        CondorLeaveUnit();
    }
    if (g_CondorPadPressed & PADRdown) {
        CondorPlayMenuSound(CONDOR_SOUND_BACK);
        angle = g_CondorOldAim;
        CondorEndAim();
        CondorLeaveUnit();
        unit->dir = angle;
        unit->aimDir = angle;
    }
}

// Sends the current unit away.
void CondorRemoveSelectedUnit(void) {
    g_CondorUnits[g_CondorCurUnit].deadTimer = CONDOR_DEAD;
    g_CondorAllyCount--;
    CondorUpdateUnitCounts();
}
