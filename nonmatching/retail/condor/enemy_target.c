//! PSYQ=3.3
#include "condor.h"

void CondorCheckMeleeStart(CondorUnit* unit, s32 index);

// The closest soldier around a place in front of the enemy, -1 for none. It looks once in
// eight frames.
static inline s16 CondorLookAround(CondorUnit* unit) {
    CondorUnit reach;
    s16 hit;

    if (unit->waitTimer == 0) {
        unit->waitTimer = (unit - g_CondorUnits + 20) & 7;
        if (unit->owner == 0xFF) {
            reach.pos.vx = unit->pos.vx;
            reach.pos.vy = unit->pos.vy - unit->deployBonus * 4;
            reach.pos.vz = unit->pos.vz;
            reach.width = reach.height = unit->deployBonus * 16;
            hit = CondorFindNearestHit(&reach, 0, CONDOR_ALLIES);
            if (hit != -1) {
                return hit;
            }
        }
    } else {
        unit->waitTimer--;
    }
    return -1;
}

// The one that has lost the most, -1 if all are well.
static inline s16 CondorFindMostHurt(CondorHit* list, s16 count) {
    CondorHit* hits;
    CondorUnit* unit;
    s16 best;
    s16 most;
    s16 lost;
    s16 i;

    best = -1;
    if (count == 0) {
        return -1;
    }
    g_CondorWoundedCount = 0;
    most = 0;
    hits = list;
    for (i = 0; i < count; hits++, i++) {
        unit = hits->unit;
        lost = unit->maxHp - unit->hp;
        if (lost != 0) {
            g_CondorWounded[g_CondorWoundedCount].unit = unit;
            g_CondorWounded[g_CondorWoundedCount].index = hits->index;
            g_CondorWoundedCount++;
            if (lost >= most) {
                most = lost;
                best = hits->index;
            }
        }
    }
    return best;
}

// Lists the soldiers of the kind that this kind of enemy beats.
static inline s16 CondorFindPrey(CondorUnit* unit, CondorHit* list, s16 count) {
    CondorHit* hits;
    CondorUnit* other;
    s16 type;
    s16 result;
    s16 i;

    if (count == 0) {
        return -1;
    }
    hits = list;
    g_CondorPreyCount = 0;
    result = -1;
    switch (unit->type) {
    case 17:
        type = 3;
        break;
    case 18:
        type = 4;
        break;
    case 19:
        type = 2;
        break;
    default:
        type = 0;
        break;
    }
    for (i = 0; i < count; i++) {
        other = hits->unit;
        hits++;
        if (other->type == type) {
            g_CondorPrey[g_CondorPreyCount].unit = other;
            g_CondorPrey[g_CondorPreyCount].index = type;
            g_CondorPreyCount++;
            result = g_CondorPreyCount;
        }
    }
    return result;
}

// Picks whom an enemy goes for, -1 for none.
s16 CondorFindTarget(CondorUnit* unit) {
    s16 hit;
    s16 best;
    s32 path;
    s32 pos;

    switch (unit->targeting) {
    case 1:
        hit = CondorLookAround(unit);
        break;
    case 2:
        hit = CondorLookAround(unit);
        if (hit != -1) {
            best = CondorFindMostHurt(g_CondorHits, g_CondorHitCount);
            if (best != -1) {
                hit = best;
            }
        }
        break;
    case 3:
        hit = CondorLookAround(unit);
        if (hit != -1) {
            best = CondorFindPrey(unit, g_CondorHits, g_CondorHitCount);
            if (best != -1) {
                best = CondorFindMostHurt(g_CondorPrey, g_CondorPreyCount);
            } else {
                best = CondorFindMostHurt(g_CondorHits, g_CondorHitCount);
            }
            if (best != -1) {
                hit = best;
            }
        }
        break;
    case 4:
        if (g_CondorEnemyCount == 1) {
            unit->animFlags = 1;
            unit->state = 1;
            unit->target = 0xFF;
            unit->owner = 0xFF;
            unit->targeting = 0;
            path = 0xA02;
            pos = unit->pathPos >> 8;
            if ((pos & 0xF) == 6) {
                path = 0x202;
            }
            unit->pathPos = path;
            CondorAdvancePath(unit);
            hit = -1;
            break;
        }
        CondorCheckMeleeStart(unit, unit - g_CondorUnits);
        hit = CondorLookAround(unit);
        break;
    default:
        hit = -1;
        break;
    }
    return hit;
}
