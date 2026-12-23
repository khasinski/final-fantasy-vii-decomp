//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 order;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 subFlags;
    /* 0x05 */ u8 pad05[0x21];
    /* 0x26 */ u16 dstX;
    /* 0x28 */ u16 dstY;
    /* 0x2A */ u8 pad2A[0x14];
    /* 0x3E */ u16 waitTimer;
    /* 0x40 */ u8 targetIdx;
    /* 0x41 */ u8 pad41[0x07];
    /* 0x48 */ u16 posX;
    /* 0x4A */ u16 posY;
    /* 0x4C */ u8 pad4C[0x2C];
} CondorUnit;

extern CondorUnit g_CondorUnits[];

void CondorInitUnitMove(CondorUnit* unit);
s16 CondorCheckGuardTarget(CondorUnit* unit);
s16 CondorAcquireGuardTarget(CondorUnit* unit);

s16 CondorCheckUnitGuard(CondorUnit* unit) {
    s16 ret;

    ret = 0;
    if (unit->subFlags & 0x80) {
        if (unit->waitTimer != 0) {
            unit->waitTimer--;
        } else {
            unit->subFlags &= 0x7F;
            CondorInitUnitMove(unit);
        }
        ret++;
    } else if (unit->targetIdx != 0xFF) {
        if (unit->waitTimer != 0) {
            unit->waitTimer--;
        } else {
            if (CondorCheckGuardTarget(unit) != 0) {
                ret = 1;
            } else {
                unit->dstX = g_CondorUnits[unit->targetIdx].posX;
                unit->dstY = g_CondorUnits[unit->targetIdx].posY;
                CondorInitUnitMove(unit);
            }
        }
    } else {
        if (unit->waitTimer != 0) {
            unit->waitTimer--;
        } else {
            if ((unit - g_CondorUnits) >= 20 || unit->order == 0) {
                if (CondorAcquireGuardTarget(unit) == 1) {
                    ret = 1;
                }
            }
        }
    }

    return ret;
}
