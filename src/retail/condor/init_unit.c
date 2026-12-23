//! PSYQ=3.3
#include "condor.h"

#define CONDOR_STAGE_FILE 0x80180000

static inline void CondorStandOn(CondorUnit* unit) {
    CondorNavTri* tri;

    tri = &g_CondorNavTris[unit->navTri];
    unit->lift = tri->centerX;
    unit->pad64 = tri->centerY;
    unit->view.vz = g_CondorCurZ;
}

// Puts a unit in a slot. The result is 1 if there is no room for it on the map. With 0x80 in the
// number of the slot the room matters for a unit behind the fighters too.
s16 CondorInitUnit(CondorUnit* unit, CondorSpawn* spawn, s32 slot, CondorPoint* point) {
    CondorUnitKind* kind;
    CondorNavTri* tri;
    u16 index;
    s32 step;

    kind = (CondorUnitKind*)(CONDOR_STAGE_FILE + *(u16*)CONDOR_STAGE_FILE);
    kind += spawn->type;
    
    unit->pos.vx = point->x;
    unit->pos.vy = 0x400 - point->y;
    unit->pos.vz = g_CondorCurZ;
    unit->view.vx = point->x - 0x100;
    unit->view.vy = 0x200 - point->y;
    unit->view.vz = g_CondorCurZ;
    unit->width = kind->width;
    unit->height = kind->height;
    unit->lift = 0;
    unit->pad62 = 0;
    unit->pad64 = 0;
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
    unit->pad20 = spawn->pad6;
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
