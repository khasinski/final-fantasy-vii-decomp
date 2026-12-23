//! PSYQ=3.3
#include "condor.h"

// Puts a unit of a kind at a point, without a slot.
#define CONDOR_TRY_AT(unit, type, point)                                                           \
    (unit)->pos.vx = (point)->x;                                                                   \
    z = g_CondorCurZ;                                                                              \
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
s32 CondorCheckNoGround(s16 type, CondorPoint* point) {
    CondorUnit unit;
    CondorUnitKind* kind;
    u16 z;

    CONDOR_TRY_AT(&unit, type, point);
    return CondorFindNav(&unit) == -1;
}

static inline void CondorStandOn(CondorUnit* unit) {
    CondorNavTri* tri;

    tri = &g_CondorNavTris[unit->navTri];
    unit->angle.vx = tri->angleX;
    unit->angle.vz = tri->angleZ;
    unit->view.vz = g_CondorCurZ;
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
    unit->pos.vz = g_CondorCurZ;
    unit->view.vx = point->x - 0x100;
    unit->view.vy = 0x200 - point->y;
    unit->view.vz = g_CondorCurZ;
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
    step = g_CondorCurZ / (u16)g_CondorMaxWait;
    unit->view.vz = g_CondorCurZ;
    unit->state = 0;
    unit->order = 0;
    unit->animFlags = 0;
    unit->deadTimer = 0;
    unit->pad08 = index;
    unit->flags = 1;
    unit->scale.vx = step;
    unit->scale.vy = step;
    unit->scale.vz = step;
    unit->type = spawn->type;
    unit->pad0C = spawn->time;
    unit->fallSpeed = kind->cost;
    unit->hp = kind->hp;
    unit->maxHp = kind->hp;
    unit->attack = kind->attack;
    unit->aiType = kind->aiType;
    unit->range = kind->range * 16;
    unit->deployBonus = kind->deployBonus;
    unit->pad17 = kind->unk0B;
    unit->stepTimer = kind->stepReload + index + 1;
    unit->targeting = spawn->pad6;
    unit->searchTimer = 0;
    unit->serial = g_CondorUnitSerials[unit->type];
    unit->hitTimer = 0;
    unit->stepReload = kind->stepReload;
    unit->pathPos = spawn->pad3 << 8;
    unit->flash = rand() & 0x3FF;
    unit->anim = 0;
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
