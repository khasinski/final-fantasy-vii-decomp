//! PSYQ=3.3
#include "line.h"
#include "open_menu.h"

// Kinds that turn to whoever attacks them.
static inline s32 CondorIsFighter(CondorUnit* unit) {
    s16 result;

    result = 0;
    switch (unit->aiType) {
    case 1:
    case 2:
    case 5:
    case 6:
    case 7:
        result = 1;
        break;
    }
    return result;
}

static inline void CondorTurnTo(CondorUnit* unit, CondorUnit* other, s16 index) {
    unit->flags |= 4;
    CondorStartLine(unit->pos.vx, unit->pos.vy, other->pos.vx, other->pos.vy);
    unit->vel.vx = g_CondorLineStepX;
    unit->vel.vy = g_CondorLineStepY;
    unit->dir = CondorDirToAngle(&unit->vel.vx);
    if (unit->owner == 0xFF) {
        unit->owner = index;
    }
}

// Starts a fight if the unit has walked into one of the other side.
void CondorCheckMeleeStart(CondorUnit* unit, s16 index) {
    CondorUnit* other;
    s16 hit;
    s32 known;

    if (unit->type < 16) {
        hit = -1;
        if (CondorIsFighter(unit)) {
            hit = CondorFindOverlaps(unit, CONDOR_ALLIES, CONDOR_FIGHTERS);
        }
    } else {
        hit = CondorFindOverlaps(unit, 0, CONDOR_ALLIES);
    }
    if (hit != -1) {
        other = &g_CondorUnits[hit];
        known = (unit->flags | other->flags) & 4;
        if (CondorIsFighter(unit)) {
            CondorTurnTo(unit, other, hit);
        }
        if (CondorIsFighter(other)) {
            CondorTurnTo(other, unit, index);
        }
        if (unit->type < 16) {
            g_CondorFocusUnit = index;
            g_CondorGoal.x = unit->pos.vx;
            g_CondorGoal.y = unit->pos.vy;
            hit = unit - g_CondorUnits;
        } else {
            g_CondorFocusUnit = hit;
            g_CondorGoal.x = other->pos.vx;
            g_CondorGoal.y = other->pos.vy;
            hit = other - g_CondorUnits;
        }
        if (known == 0) {
CondorOpenUnitMenu(1, 0, hit);
        }
    }
}
