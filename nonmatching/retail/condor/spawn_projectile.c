//! PSYQ=3.3
#include "combat.h"
#include "angle.h"
#include "anim_step.h"
#include "line.h"
#include "spawn.h"

// 6 differences, 8 bytes too long: the address in CondorReadAnimStep is made in another register.
// A dead store under a condition in there hides them, which says nothing about the original.

// Throws something of a type, which is 0 or 1 for the two bombs. The result is the
// number of its unit, -1 when there is no place for one.
s16 CondorSpawnProjectile(CondorUnit* owner, s16 type) {
    u16 slot;
    CondorPoint point;
    CondorUnit* unit;
    u8* data;
    s16 dist;
    s16 fall;
    s16 i;

    slot = CondorFindFreeProjectile();
    if (slot != 0xFFFF) {
        if (type < 2) {
            i = 24;
        } else {
            i = type;
        }
        g_CondorSpawnBuf->type = i;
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
        unit->pos.vz -= 20;
        unit->view.vz -= 20;
        unit->attack = owner->attack;
        unit->stepTimer = 1;
        unit->stepReload = 1;
        unit->unitClass = owner->type;
        if (type < 25) {
            if (type < 2) {
                unit->frame = type;
                unit->hp = owner->hp;
                unit->unitClass = owner->unitClass;
            } else {
                unit->hp = owner->range;
            }
            CondorStartProjectile(owner, unit);
            data = (u8*)CONDOR_DATA;
            CondorReadAnimStep(unit, data);
        }
        unit->maxHp = unit->hp;
        switch (unit->frame) {
        case 2:
        case 3:
            CondorTurnStep(unit->dir, owner->range);
            break;
        default:
            CondorTurnStep(unit->dir, 100);
            break;
        }
        unit->targetX = unit->pos.vx + g_CondorLineStepX;
        unit->targetY = unit->pos.vy + g_CondorLineStepY;
        CondorStartLine(unit->pos.vx, unit->pos.vy, unit->targetX, unit->targetY);
        unit->vel.vx = g_CondorLineStepX;
        unit->vel.vy = g_CondorLineStepY;
        switch (unit->frame) {
        case 2:
        case 3:
            if (unit->vel.vx == 0x100) {
                dist = unit->pos.vx - unit->targetX;
            } else {
                dist = unit->pos.vy - unit->targetY;
            }
            if (dist < 0) {
                dist = -dist;
            }
            fall = 0;
            for (i = 0; i < dist / 2; i++) {
                fall += 20;
            }
            unit->fallSpeed = dist * 2 - fall;
            break;
        }
        return slot;
    }
    return -1;
}
