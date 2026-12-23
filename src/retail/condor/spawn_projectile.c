//! PSYQ=3.3

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 x;
    /* 0x02 */ u8 y;
    /* 0x03 */ u8 unk03;
    /* 0x04 */ u16 unk04;
} CondorSpawnDesc;

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x32];
    /* 0x34 */ u16 unk34;
    /* 0x36 */ u8 pad36[0x12];
    /* 0x48 */ u16 x;
    /* 0x4A */ u16 y;
    /* 0x4C */ u16 z;
    /* 0x4E */ u16 pad4E;
    /* 0x50 */ u16 mapX;
    /* 0x52 */ u16 mapY;
    /* 0x54 */ u16 mapZ;
    /* 0x56 */ u8 pad56[0x22];
} CondorUnit;

extern CondorUnit g_CondorUnits[];
extern CondorSpawnDesc* g_CondorSpawnDesc;

void CondorSpawnEnemyUnit(CondorUnit* unit, CondorSpawnDesc* desc, s32 idx, SVECTOR* pos);

static inline u16 CondorFindFreeProjectileSlot(void) {
    s32 i;
    CondorUnit* unit;

    unit = &g_CondorUnits[0x28];
    for (i = 0x28; i < 0x45; i++, unit++) {
        if (unit->flags == 0) {
            return i;
        }
    }
    return 0xFFFF;
}

s16 CondorSpawnProjectile(CondorUnit* src, u8 type) {
    u16 idx;
    SVECTOR pos;
    CondorUnit* dst;

    idx = CondorFindFreeProjectileSlot();
    if (idx != 0xFFFF) {
        g_CondorSpawnDesc->type = type;
        g_CondorSpawnDesc->unk04 = g_CondorSpawnDesc->unk03 = 0;
        g_CondorSpawnDesc->x = g_CondorSpawnDesc->y = 0;

        pos.vx = g_CondorSpawnDesc->x;
        pos.vy = g_CondorSpawnDesc->y;
        dst = &g_CondorUnits[idx];
        CondorSpawnEnemyUnit(dst, g_CondorSpawnDesc, idx, &pos);

        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        dst->mapX = src->mapX;
        dst->mapY = src->mapY;
        dst->mapZ = src->mapZ;
        dst->unk34 = src->unk34;
        return idx;
    }
    return -1;
}
