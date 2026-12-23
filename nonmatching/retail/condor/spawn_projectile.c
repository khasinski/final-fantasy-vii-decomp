//! PSYQ=3.3
#include "condor.h"
#include "line.h"

void CondorStartProjectile(CondorUnit* owner, CondorUnit* unit);

// Goes on in the script of the movement and shows the frame it names. Each step has
// the frame and how long it stays; 0xFFFE starts again and 0xFFFF ends the script.
static inline u16 CondorReadAnimStep(CondorUnit* unit, u8* data) {
    u16 step;
    s32 frame;
    s32 place;

    place = (u16)(unit->animScript + unit->animPos);
    place += (s32)data;
    step = *(u16*)place;
    if (step == 0xFFFF) {
        unit->frameTimer = 0xFF;
        CondorShowUnitFrame(unit);
        return 0;
    }
    if (step == 0xFFFE) {
        unit->animPos = 0;
        step = *(u16*)(data + unit->animScript);
    }
    frame = step & 0xFF;
    if (step & 0x80) {
        frame = 0;
    }
    unit->frame = frame;
    unit->frameTimer = step >> 8;
    if (!(step & 0x80)) {
        CondorShowUnitFrame(unit);
    }
    unit->animPos += 2;
    return step;
}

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

static inline void CondorSetSpawnType(u8 type) {
    g_CondorSpawnBuf->type = type;
}

// The way to a point at a distance, for one that looks up at 0.
static inline void CondorAngleToOffset(s16 angle, s16 radius) {
    s32 sine;
    s32 cosine;
    s32 rest;

    rest = angle & 0x3FF;
    sine = (rsin(rest) * radius) >> 12;
    cosine = (rcos(rest) * radius) >> 12;
    rest = angle & 0xC00;
    switch ((u16)(angle & 0xC00)) {
    case 0:
        g_CondorLineStepX = -sine;
        g_CondorLineStepY = cosine;
        break;
    case 0x400:
        g_CondorLineStepX = -cosine;
        g_CondorLineStepY = -sine;
        break;
    case 0x800:
        g_CondorLineStepX = sine;
        g_CondorLineStepY = -cosine;
        break;
    case 0xC00:
        g_CondorLineStepX = cosine;
        g_CondorLineStepY = sine;
        break;
    default:
        g_CondorLineStepX = sine;
        g_CondorLineStepY = cosine;
        break;
    }
}

// Throws something of a type, which is 0 or 1 for the two bombs. The result is the
// number of its unit, -1 when there is no place for one.
s16 CondorSpawnProjectile(CondorUnit* owner, s16 type) {
    u16 slot;
    CondorPoint point;
    CondorUnit* unit;
    u8* data;
    s16 kind;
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
        CondorAngleToOffset(unit->dir, owner->range);
        break;
    default:
        CondorAngleToOffset(unit->dir, 100);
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
