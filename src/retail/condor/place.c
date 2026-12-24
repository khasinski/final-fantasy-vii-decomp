//! PSYQ=3.3
#include "spawn.h"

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
    setVector(&unit->view, g_CondorLineStepX, 0, -g_CondorLineStepY);
}

// One of the three enemies beside the kind in front: CondorDrawRing shows the one that it beats and the one that beats
// it. An inline function gives other code.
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
    u8 kinds0[CONDOR_RING_KINDS] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_CATAPULT,
    };
    u8 kinds1[CONDOR_RING_KINDS] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_CATAPULT, CONDOR_FIRE_CATAPULT,
    };
    u8 kinds2[CONDOR_RING_KINDS] = {
        CONDOR_FIGHTER, CONDOR_ATTACKER, CONDOR_DEFENDER, CONDOR_SHOOTER, CONDOR_REPAIRER, CONDOR_WORKER,
        CONDOR_STONER, CONDOR_TRISTONER, CONDOR_CATAPULT,
    };
    u8 kinds3[CONDOR_RING_KINDS] = {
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
    for (i = 0; i < CONDOR_RING_KINDS; i++) {
        g_CondorRingKinds[i] = *kinds++;
    }

    g_CondorPauseFlag = 1;
    CondorDarkenMap();
    count = 0;
    slot = CONDOR_RING;
    g_CondorRingFront = 0;
    g_CondorAimAngle = 0;
    g_CondorRingTurn = 0;
    g_CondorMarkSpin = 0;
    g_CondorSoldierSpin = 0;
    g_CondorRingInfo = 0;
    setVector(&g_CondorRingSpin, 0, 0, 0);
    setVector(&g_CondorRingTrans, 0, 0, g_CondorScreenDist * 2);
    setVector(&g_CondorRingAngle, 0xB8, 0, 0);
    setVector(&g_CondorRingScale, g_CondorScreenDist, g_CondorScreenDist, g_CondorScreenDist);

    unit = &g_CondorUnits[slot];
    g_CondorSpawnBuf->type = g_CondorRingKinds[g_CondorListTop];
    g_CondorSpawnBuf->path = 0;
    g_CondorSpawnBuf->time = 0;
    point.x = g_CondorCursor.x;
    point.y = CONDOR_MAP_HEIGHT - g_CondorCursor.y;
    point.z = -40;
    i = CondorInitUnit(unit, g_CondorSpawnBuf, CONDOR_NEEDS_ROOM | CONDOR_RING, &point);
    if (i == 1) {
        CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
        unit->flags = 0;
        return 1;
    }
    CondorPlayMenuSound(CONDOR_SOUND_OK);
    CondorShowRingUnit(unit);
    setVector(&g_CondorRingCenter, unit->view.vx, unit->view.vy, unit->view.vz - 0x118);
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

// Left and right turn the unit as it sees them, a quarter of the circle at the most: it looks down the map, so left
// turns it to the right side of the screen.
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
