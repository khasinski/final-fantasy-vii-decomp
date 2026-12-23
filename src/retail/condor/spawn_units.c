//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x0 */ u8 type;
    /* 0x1 */ u8 x;
    /* 0x2 */ u8 y;
    /* 0x3 */ u8 unk03;
    /* 0x4 */ u16 time;
    /* 0x6 */ u8 unk06;
    /* 0x7 */ u8 pad07;
} CondorSpawnDesc;

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 y;
    /* 0x4 */ u8 type;
    /* 0x5 */ u8 pad05;
    /* 0x6 */ u16 hp;
} CondorSavedAlly;

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x04];
    /* 0x06 */ u16 id;
    /* 0x08 */ u8 pad08[0x19];
    /* 0x21 */ u8 serial;
    /* 0x22 */ u8 pad22[0x12];
    /* 0x34 */ u16 hp;
    /* 0x36 */ u16 maxHp;
    /* 0x38 */ u8 pad38[0x40];
} CondorUnit;

extern s32 g_CondorGameMode;
extern s16 g_CondorStageIdx;
extern s16 g_CondorGameSpeed;
extern s32 g_CondorSpawnTimer;
extern s16 g_CondorCurTimeSec;
extern s16 g_CondorNextSpawnSec;
extern s32 g_CondorAllyCount;
extern s32 g_CondorEnemyCount;
extern s32 g_CondorEnemyWaveIdx;
extern CondorSpawnDesc* g_CondorSpawnBuf;
extern CondorUnit g_CondorUnits[40];
extern CondorSavedAlly g_CondorSavedAllies[];
extern u8 g_CondorUnitSerial[];

s16 CondorInitUnit(CondorUnit* unit, CondorSpawnDesc* desc, s32 slot, u16* pos);
void CondorUpdateUnitCounts(void);

void CondorSpawnInitialAllies(void) {
    CondorUnit* unit;
    CondorSpawnDesc* desc;
    CondorSavedAlly* saved;
    s32 unused[2];
    u16 pos[2];
    s16 res;
    u8 serial;
    s32 slot;
    u16 hp;

    if (g_CondorGameMode == 0) {
        unit = g_CondorUnits;
        desc = (CondorSpawnDesc*)(0x80180000 + *(u16*)0x80180008);
        while (desc->type != 0xFF) {
            slot = g_CondorAllyCount;
            g_CondorSpawnBuf->type = desc->type;
            g_CondorSpawnBuf->x = desc->x;
            g_CondorSpawnBuf->y = desc->y;
            g_CondorSpawnBuf->unk03 = desc->unk03;
            g_CondorSpawnBuf->time = desc->time;
            g_CondorSpawnBuf->unk06 = desc->unk06;
            pos[0] = g_CondorSpawnBuf->x << 4;
            pos[1] = g_CondorSpawnBuf->y << 4;
            if (CondorInitUnit(unit, g_CondorSpawnBuf, slot, pos) == 0) {
                serial = g_CondorUnitSerial[unit->id];
                unit->serial = serial;
                serial++;
                if (serial >= 100) {
                    serial = 1;
                }
                g_CondorUnitSerial[unit->id] = serial;
                unit++;
                g_CondorAllyCount++;
            }
            desc++;
        }
    }

    if (g_CondorGameMode == 2) {
        unit = g_CondorUnits;
        saved = g_CondorSavedAllies;
        while (saved->x != -1) {
            slot = g_CondorAllyCount;
            g_CondorSpawnBuf->type = saved->type;
            g_CondorSpawnBuf->x = 0;
            g_CondorSpawnBuf->y = 0;
            g_CondorSpawnBuf->unk03 = 0;
            g_CondorSpawnBuf->time = g_CondorSpawnBuf->unk06 = 0;
            pos[0] = saved->x;
            pos[1] = saved->y;
            res = CondorInitUnit(unit, g_CondorSpawnBuf, slot, pos);
            if (unit->flags != 0) {
                hp = saved->hp;
                unit->hp = hp;
                unit->maxHp = hp;
            }
            if (res == 0) {
                serial = g_CondorUnitSerial[unit->id];
                unit->serial = serial;
                serial++;
                if (serial >= 100) {
                    serial = 1;
                }
                g_CondorUnitSerial[unit->id] = serial;
                unit++;
                g_CondorAllyCount++;
            }
            saved++;
        }
    }

    CondorUpdateUnitCounts();
}

static inline u16 CondorFindFreeEnemySlot(void) {
    s32 i;
    CondorUnit* unit;

    unit = &g_CondorUnits[20];
    for (i = 20; i < 40; i++, unit++) {
        if (unit->flags == 0) {
            return i;
        }
    }
    return 0xFFFF;
}

void CondorSpawnNextEnemy(void) {
    CondorSpawnDesc* desc;
    s32 timer;
    u16 slot;
    u16 pos[2];
    CondorUnit* unit;
    u8 serial;

    if (g_CondorGameMode == 1) {
        return;
    }

    desc = (CondorSpawnDesc*)(0x80180000 + ((u16*)0x8018000A)[g_CondorStageIdx]);
    desc += g_CondorEnemyWaveIdx;
    if (desc->type == 0xFF) {
        return;
    }
    if (g_CondorEnemyCount >= 20) {
        return;
    }

    g_CondorSpawnTimer = g_CondorGameSpeed + g_CondorSpawnTimer;
    timer = g_CondorSpawnTimer;
    if (timer != 0) {
        timer /= 60;
    }
    g_CondorCurTimeSec = timer;
    g_CondorNextSpawnSec = desc->time;
    if (timer < desc->time) {
        return;
    }

    slot = CondorFindFreeEnemySlot();
    if (slot == 0xFFFF) {
        return;
    }

    g_CondorSpawnBuf->type = desc->type;
    g_CondorSpawnBuf->x = desc->x;
    g_CondorSpawnBuf->y = desc->y;
    g_CondorSpawnBuf->unk03 = desc->unk03;
    g_CondorSpawnBuf->time = desc->time;
    g_CondorSpawnBuf->unk06 = desc->unk06;
    pos[0] = g_CondorSpawnBuf->x << 4;
    pos[1] = g_CondorSpawnBuf->y << 4;
    unit = &g_CondorUnits[slot];
    if (CondorInitUnit(unit, g_CondorSpawnBuf, slot, pos) == 0) {
        g_CondorEnemyCount++;
        CondorUpdateUnitCounts();
        serial = g_CondorUnitSerial[unit->id];
        unit->serial = serial;
        serial++;
        if (serial >= 100) {
            serial = 1;
        }
        g_CondorUnitSerial[unit->id] = serial;
        g_CondorEnemyWaveIdx++;
    }
}
