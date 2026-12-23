//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 order;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 subFlags;
    /* 0x05 */ u8 pad05[0x25];
    /* 0x2A */ u8 state;
    /* 0x2B */ u8 pad2B;
    /* 0x2C */ u8 animDone;
    /* 0x2D */ u8 pad2D;
    /* 0x2E */ u8 projIdx;
    /* 0x2F */ u8 pad2F[0x0D];
    /* 0x3C */ u8 recoverTime;
    /* 0x3D */ u8 reloadTime;
    /* 0x3E */ u16 waitTimer;
    /* 0x40 */ u8 pad40[0x38];
} CondorUnit;

extern CondorUnit g_CondorUnits[];

s16 CondorSpawnSubProj(CondorUnit* unit, s32 type);
void CondorResetUnitAnim(CondorUnit* unit);

void CondorUpdateShooterUnit(CondorUnit* unit) {
    u16 changed;
    s16 idx;

    changed = 0;
    switch (unit->order) {
    case 0:
        if (unit->waitTimer != 0) {
            unit->waitTimer--;
        } else {
            changed = 1;
            unit->order = 2;
            unit->state = 2;
            unit->subFlags |= 2;
        }
        break;
    case 2:
        if (unit->animDone == 0xFF) {
            if (unit->projIdx == 0) {
                idx = CondorSpawnSubProj(unit, 24);
                if (idx != -1) {
                    unit->projIdx = idx;
                }
            } else if (g_CondorUnits[unit->projIdx].flags == 0) {
                changed = 1;
                unit->order = 4;
                unit->state = 5;
                unit->projIdx = 0;
                unit->waitTimer = unit->recoverTime;
                unit->subFlags &= 0xFD;
            }
        }
        break;
    case 4:
        if (unit->waitTimer != 0) {
            unit->waitTimer--;
        } else {
            changed = 1;
            unit->order = 0;
            unit->state = 0;
            unit->projIdx = 0;
            unit->waitTimer = unit->reloadTime;
        }
        break;
    }

    if (changed != 0) {
        CondorResetUnitAnim(unit);
    }
}
