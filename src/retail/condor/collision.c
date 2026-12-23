//! PSYQ=3.3
#include "condor.h"

// The ways that a unit goes, one of the first two together with one of the others.
#define CONDOR_UP 1
#define CONDOR_DOWN 2
#define CONDOR_LEFT 4
#define CONDOR_RIGHT 8

// Finds a way past the units that touch this one. The result is 0 when there is none, 1 when it
// has moved a pixel aside, and 0x80 when nothing is in the way.
s16 CondorResolveUnitCollision(CondorUnit* unit) {
    s16 blocked;
    s16 open;
    s16 dir;
    s16 i;

    blocked = 0;
    open = 0;
    dir = 0;
    if (unit->vel.vy != 0) {
        if (unit->vel.vy < 0) {
            dir = CONDOR_UP;
        } else {
            dir = CONDOR_DOWN;
        }
    }
    if (unit->vel.vx != 0) {
        if (unit->vel.vx < 0) {
            dir |= CONDOR_LEFT;
        } else {
            dir |= CONDOR_RIGHT;
        }
    }
    for (i = 0; i < g_CondorHitCount; i++) {
        open |= CondorCheckCollision(unit, g_CondorHits[i].unit, dir);
        if (open != 0) {
            blocked++;
        }
    }
    if (open == 0 && blocked == 0) {
        if (!(unit->flags & CONDOR_UNIT_ASIDE)) {
            return 0x80;
        }
        open = unit->lastHitDir;
    }
    if ((open & (CONDOR_UP | CONDOR_DOWN)) && (open & (CONDOR_LEFT | CONDOR_RIGHT))) {
    stuck:
        return 0;
    }
    if (dir == open) {
        goto stuck; // the original jumps back to the first return, which a second return 0 does not give
    }
    i = 1;
    switch (open) {
    case CONDOR_UP:
    case CONDOR_DOWN:
        if (unit->vel.vy < 0) {
            unit->pos.vy--;
            unit->view.vy--;
        }
        if (unit->vel.vy > 0) {
            unit->pos.vy++;
            unit->view.vy++;
        }
        break;
    case CONDOR_LEFT:
    case CONDOR_RIGHT:
        if (unit->vel.vx < 0) {
            unit->pos.vx--;
            unit->view.vx--;
        }
        if (unit->vel.vx > 0) {
            unit->pos.vx++;
            unit->view.vx++;
        }
        break;
    case 0:
    default:
        i = 0;
        break;
    }
    if (i != 0) {
        unit->lastHitDir = open;
        unit->flags |= CONDOR_UNIT_ASIDE;
    }
    return i;
}
