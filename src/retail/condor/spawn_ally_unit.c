//! PSYQ=3.3

#include <common.h>
#include <libgte.h>

typedef struct {
    u16 flags;
    u8 pad2[4];
    u16 typeId;
    u8 pad8[11];
    u8 aiType;
    u8 range;
    u8 pad15[12];
    u8 serialNo;
    u8 pad22[54];
    s16 velX;
    s16 velY;
    u8 pad5C[28];
} CondorUnit;

typedef struct {
    u8 unitType;
    u8 pad1[2];
    u8 unk3;
    u16 unk4;
} CondorSpawnSpec;

typedef struct {
    u16 cmd;
    u16 pad;
    s32 param1;
    s32 param2;
} CondorSfxCmd;

extern CondorUnit g_CondorAllies[20];
extern CondorUnit g_CondorPreviewUnits[];
extern CondorSpawnSpec* g_CondorSpawnSpecPtr;
extern s32 g_CondorSubMode;
extern s16 g_CondorPlacedSlot;
extern u16 g_CondorCursor[2];
extern CondorSfxCmd g_CondorSfxCmd;
extern s32 g_CondorGil;
extern s32 g_CondorUnitCost;
extern s32 g_CondorAllyCount;
extern u8 g_CondorUnitSerials[];
extern s16 g_CondorSelectedAlly;
extern s16 g_CondorUnk15256;
extern s16 g_CondorUnk15248;
extern s16 g_CondorUnk14884;
extern s16 g_CondorPreviewCount;
extern s16 g_CondorUnk15236;
extern s16 g_CondorUnk15228;
extern s16 g_CondorUnk15232;
extern s16 g_CondorPauseFlag;
extern s32 g_CondorBattleState;
extern s16 g_CondorUnk20648;

s16 CondorPlaceUnit(CondorUnit* unit, CondorSpawnSpec* spec, s32 unused, SVECTOR* pos);
void CondorPlaySfx(void);
void CondorOnUnitPlaced(void);

s32 CondorSpawnAllyUnit(u8 unitType) {
    SVECTOR pos;
    s32 i;
    u16 slot;
    CondorUnit* unit;
    CondorUnit* p;

    p = g_CondorAllies;
    for (i = 0; i < 20; i++, p++) {
        if (p->flags == 0) {
            slot = i;
            goto found;
        }
    }
    slot = 0xFFFF;
found:

    if (slot != 0xFFFF) {
        g_CondorSubMode = 8;
        g_CondorPlacedSlot = slot;
        g_CondorSpawnSpecPtr->unitType = unitType;
        g_CondorSpawnSpecPtr->unk3 = 0;
        g_CondorSpawnSpecPtr->unk4 = 0;
        pos.vz = 40;
        pos.vx = g_CondorCursor[0];
        pos.vy = 0x400 - g_CondorCursor[1];

        unit = &g_CondorAllies[slot];
        if (CondorPlaceUnit(unit, g_CondorSpawnSpecPtr, (s32)slot, &pos) == 1) {
            g_CondorSfxCmd.cmd = 0x2B;
            g_CondorSfxCmd.param1 = 0x40;
            g_CondorSfxCmd.param2 = 3;
            CondorPlaySfx();
            unit->flags = 0;
            g_CondorSubMode = 0;
            return 1;
        }

        g_CondorSfxCmd.cmd = 0x2B;
        g_CondorSfxCmd.param1 = 0x40;
        g_CondorSfxCmd.param2 = 1;
        CondorPlaySfx();

        unit->velY = 0;
        unit->velX = 0;
        g_CondorGil -= g_CondorUnitCost;
        g_CondorAllyCount++;

        {
            u8 serial = g_CondorUnitSerials[unit->typeId];
            unit->serialNo = serial;
            serial++;
            if (serial >= 100) {
                serial = 1;
            }
            g_CondorUnitSerials[unit->typeId] = serial;
        }

        g_CondorSelectedAlly = slot;
        CondorOnUnitPlaced();
    }

    if (unit->aiType == 3 || unit->aiType == 4) {
        s16 range;
        g_CondorSubMode = 8;
        range = unit->range;
        g_CondorUnk15256 = 0x200;
        g_CondorUnk15248 = 0;
        g_CondorUnk14884 = range;
    } else {
        CondorUnit* q = g_CondorPreviewUnits;
        s32 n = g_CondorPreviewCount;
        g_CondorUnk15236 = 1;
        g_CondorUnk15228 = 1;
        g_CondorUnk15232 = 1;
        g_CondorPauseFlag = 0;
        for (i = 0; i < n; i++, q++) {
            q->flags = 0;
        }
        if (g_CondorBattleState == 1) {
            g_CondorUnk20648 = 12;
        }
        g_CondorSubMode = 0;
    }
    return 0;
}
