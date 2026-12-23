//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 order;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 subFlags;
    /* 0x05 */ u8 pad05[0x0B];
    /* 0x10 */ u8 hp;
    /* 0x11 */ u8 maxHp;
    /* 0x12 */ u8 pad12[0x06];
    /* 0x18 */ u16 cooldown;
    /* 0x1A */ u16 reload;
    /* 0x1C */ u8 pad1C[0x0A];
    /* 0x26 */ u16 dstX;
    /* 0x28 */ u16 dstY;
    /* 0x2A */ u8 pad2A[0x12];
    /* 0x3C */ u8 healRate;
    /* 0x3D */ u8 pad3D[0x03];
    /* 0x40 */ u8 targetIdx;
    /* 0x41 */ u8 pad41[0x17];
    /* 0x58 */ u16 velX;
    /* 0x5A */ u16 velY;
    /* 0x5C */ u8 pad5C[0x1C];
} CondorUnit;

typedef struct {
    /* 0x00 */ CondorUnit* unit;
    /* 0x04 */ s32 dist;
} CondorOverlap;

extern CondorUnit g_CondorUnits[];
extern CondorOverlap g_CondorOverlaps[];
extern s16 g_CondorOverlapCount;

void CondorFindOverlaps(CondorUnit* unit, s32 startIdx, s32 endIdx);
void CondorResetUnitAnim(CondorUnit* unit);

void CondorUpdateRepairUnit(CondorUnit* unit) {
    s16 i;
    s16 repaired;
    CondorUnit* other;

    if ((unit->subFlags & 4) == 0) {
        return;
    }

    if (g_CondorUnits[unit->targetIdx].flags == 0) {
        unit->subFlags = 0;
        unit->velY = 0;
        unit->velX = 0;
        unit->dstY = 0;
        unit->dstX = 0;
        g_CondorOverlapCount = 0;
    }

    CondorFindOverlaps(unit, 0, 19);
    repaired = 0;
    if (g_CondorOverlapCount != 0) {
        for (i = 0; i < g_CondorOverlapCount; i++) {
            other = g_CondorOverlaps[i].unit;
            if (other == &g_CondorUnits[unit->targetIdx]) {
                unit->order = 4;
                unit->velY = 0;
                unit->velX = 0;
                unit->dstY = 0;
                unit->dstX = 0;
                unit->subFlags &= 0xFE;
                if (other->hp < other->maxHp) {
                    other->flags |= 0x40;
                    unit->cooldown = unit->healRate * unit->reload;
                    repaired++;
                } else {
                    unit->subFlags = 0;
                }
            }
        }
    }

    if (repaired == 0 && (unit->subFlags & 1) == 0) {
        unit->subFlags = 0;
        unit->order = 0;
        CondorResetUnitAnim(unit);
    }
}
