//! PSYQ=3.3
#include "anim_step.h"
#include "line.h"
#include "nav.h"

// The first half-words of the file are the places of its parts. This one lists the paths of the
// enemies, and a path lists points of the map in sixteenths, x in the low byte.
#define CONDOR_PATHS (CONDOR_DATA + 4)
#define CONDOR_PATH_END 0xFF

// Sends an enemy to the next point of its path. A soldier stands and looks up.
void CondorAdvancePath(CondorUnit* unit) {
    u8* data;
    u16* place;
    u16 point;

    unit->fracX = 0;
    unit->fracY = 0;
    unit->vel.vx = 0;
    unit->vel.vy = 0;
    unit->vel.vz = 0;
    if (unit->type < CONDOR_ENEMY) {
        unit->vel.vy = 0x100;
        unit->targetX = 0;
        unit->targetY = 0;
        unit->pathPos = 0;
        unit->dir = CondorDirToAngle(&unit->vel);
    } else {
        data = (u8*)CONDOR_DATA;
        place = (u16*)(data + *(u16*)CONDOR_PATHS);
        place += unit->pathPos >> 8;
        place = (u16*)(data + *place);
        place += unit->pathPos & 0xFF;
        point = *place;
        if ((point & 0xFF) != CONDOR_PATH_END) {
            unit->pathPos++;
            unit->targetX = (point & 0xFF) << 4;
            unit->targetY = 0x400 - ((point >> 8) << 4);
            CondorStartLine(unit->pos.vx, unit->pos.vy, unit->targetX, unit->targetY);
            unit->vel.vx = g_CondorLineStepX;
            unit->vel.vy = g_CondorLineStepY;
            unit->dir = CondorDirToAngle(&unit->vel);
        } else {
            unit->dir = 0x800;
            unit->animFlags &= 0xFF & ~CONDOR_MOVES;
        }
    }
    unit->flash = 0;
    unit->aimDir = 0;
}

// Starts the movement that the unit has in anim. The result is 0 if its kind has none.
s32 CondorResetUnitAnim(CondorUnit* unit) {
    u8* data;
    s32 place;
    s32 step;
    u16 script;

    unit->frame = 0;
    unit->frameTimer = 0;
    unit->duelStep = 0;
    unit->damage = 0;
    unit->unused2F = 0;
    unit->animPos = 0;
    data = (u8*)CONDOR_DATA;
    place = *(u16*)(data + 6) + unit->type * 16;
    place += unit->anim * 2;
    script = *(u16*)(data + place);
    unit->animScript = script;
    if ((script & 0xFF) == 0xFF) {
        return 0;
    }
    script = CondorReadAnimStep(unit, data);
    return script;
}

// Puts a unit of a kind at a point, without a slot.
#define CONDOR_TRY_AT(unit, type, point)                                                           \
    (unit)->pos.vx = (point)->x;                                                                   \
    z = g_CondorScreenDist;                                                                              \
    (unit)->pos.vy = 0x400 - (point)->y;                                                           \
    (unit)->pos.vz = z;                                                                            \
    kind = (CondorUnitKind*)(CONDOR_DATA + *(u16*)CONDOR_DATA);                                    \
    kind += type;                                                                                  \
    (unit)->view.vx = (point)->x - 0x100;                                                          \
    (unit)->view.vy = 0x200 - (point)->y;                                                          \
    (unit)->view.vz = z;                                                                           \
    (unit)->width = kind->width;                                                                   \
    (unit)->height = kind->height

// The result is 1 if a unit of this kind cannot stand at a point.
s16 CondorCheckPlace(s16 type, CondorPoint* point) {
    CondorUnit unit;
    CondorUnit* self = &unit;
    CondorUnitKind* kind;
    u16 z;
    s32 result;

    CONDOR_TRY_AT(self, type, point);
    CondorCountOverlaps(self, 0, CONDOR_FIGHTERS - 1);
    result = 1;
    if (g_CondorHitCount == 0) {
        result = CondorFindNav(self);
        return result == -1;
    }
    return result;
}

// The same without a look at the other units.
s16 CondorCheckNoGround(s16 type, CondorPoint* point) {
    CondorUnit unit;
    CondorUnitKind* kind;
    u16 z;

    CONDOR_TRY_AT(&unit, type, point);
    return CondorFindNav(&unit) == -1;
}

// Puts a unit in a slot. The result is 1 if there is no room for it on the map. With 0x80 in the
// number of the slot the room matters for a unit behind the fighters too.
s16 CondorInitUnit(CondorUnit* unit, CondorSpawn* spawn, s32 slot, CondorPoint* point) {
    CondorUnitKind* kind;
    CondorNavTri* tri;
    u16 index;
    s32 step;

    kind = (CondorUnitKind*)(CONDOR_DATA + *(u16*)CONDOR_DATA);
    kind += spawn->type;

    unit->pos.vx = point->x;
    unit->pos.vy = 0x400 - point->y;
    unit->pos.vz = g_CondorScreenDist;
    unit->view.vx = point->x - 0x100;
    unit->view.vy = 0x200 - point->y;
    unit->view.vz = g_CondorScreenDist;
    unit->width = kind->width;
    unit->height = kind->height;
    unit->angle.vx = 0;
    unit->angle.vy = 0;
    unit->angle.vz = 0;
    index = slot & 0x7F;
    if ((slot & 0x7F) < CONDOR_FIGHTERS || (slot & 0x80)) {
        CondorCountOverlaps(unit, 0, CONDOR_FIGHTERS - 1);
        if (g_CondorHitCount != 0) {
            return 1;
        }
        unit->navTri = CondorFindNav(unit);
        if ((s16)unit->navTri == -1) {
            return 1;
        }
        CondorStandOn(unit);
    }
    step = g_CondorScreenDist / (u16)g_CondorScaleDivisor;
    unit->view.vz = g_CondorScreenDist;
    unit->state = CONDOR_STANDS;
    unit->order = 0;
    unit->animFlags = 0;
    unit->deadTimer = 0;
    unit->slot = index;
    unit->flags = CONDOR_UNIT_USED;
    unit->scale.vx = step;
    unit->scale.vy = step;
    unit->scale.vz = step;
    unit->type = spawn->type;
    unit->spawnTime = spawn->time;
    unit->fallSpeed = kind->cost;
    unit->hp = kind->hp;
    unit->maxHp = kind->hp;
    unit->attack = kind->attack;
    unit->aiType = kind->aiType;
    unit->range = kind->range * 16;
    unit->sight = kind->sight;
    unit->unused17 = kind->unused0B;
    unit->stepTimer = kind->stepReload + index + 1;
    unit->targeting = spawn->targeting;
    unit->searchTimer = 0;
    unit->serial = g_CondorUnitSerials[unit->type];
    unit->hitTimer = 0;
    unit->stepReload = kind->stepReload;
    unit->pathPos = spawn->path << 8;
    unit->flash = rand() & 0x3FF;
    unit->anim = CONDOR_ANIM_STAND;
    CondorResetUnitAnim(unit);
    unit->frameTimer += index & 7;
    unit->recoverTime = kind->recoverTime;
    unit->reloadTime = kind->reloadTime;
    unit->waitTimer = kind->reloadTime;
    unit->target = 0xFF;
    unit->owner = 0xFF;
    unit->unitClass = unit->type;
    CondorAdvancePath(unit);
    if (unit->targetX == unit->pos.vx && unit->targetY == unit->pos.vy) {
        CondorAdvancePath(unit);
    }
    if (unit - g_CondorUnits >= CONDOR_ALLIES) {
        unit->fallSpeed = 0;
    }
    return 0;
}
