//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 state;
    /* 0x03 */ u8 unk03;
    /* 0x04 */ u8 animFlags;
    /* 0x05 */ u8 pad05[0x21];
    /* 0x26 */ u16 targetX;
    /* 0x28 */ u16 targetY;
    /* 0x2A */ u8 animMode;
    /* 0x2B */ u8 unk2B;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 pad2F[0x0F];
    /* 0x3E */ u16 unk3E;
    /* 0x40 */ u8 targetIdx;
    /* 0x41 */ u8 unk41;
    /* 0x42 */ u8 pad42[0x06];
    /* 0x48 */ u16 x;
    /* 0x4A */ u16 y;
    /* 0x4C */ u8 pad4C[0x0C];
    /* 0x58 */ s16 vel[3];
    /* 0x5E */ u8 pad5E[0x1A];
} CondorUnit;

extern CondorUnit g_CondorUnits[];
extern u16 g_CondorTargetPos[2];

void CondorAimAtBase(CondorUnit* unit);
void CondorResetUnitAnim(CondorUnit* unit);

void CondorUpdateUnitState(CondorUnit* unit) {
    s16 changed;
    s32 tgt;

    changed = 0;
    switch (unit->state) {
    case 0:
        if (unit->animMode != 0) {
            changed++;
            unit->animMode = 0;
            unit->animFlags = 0;
            unit->unk41 = 0xFF;
            unit->vel[1] = 0;
            unit->vel[0] = 0;
            unit->targetY = 0;
            unit->targetX = 0;
        }
        break;

    case 1:
        if (unit->animMode != 1) {
            changed++;
            unit->animMode = 1;
            unit->animFlags |= 1;
        }
        break;

    case 2:
        break;

    case 3:
        if (unit->animMode != 1) {
            changed++;
            unit->animMode = 1;
            unit->animFlags |= 1;
        }
        tgt = unit->targetIdx;
        if (tgt != -1) {
            if (unit->state == 3 || unit->state == 5) {
                if (g_CondorUnits[tgt].flags != 0) {
                    g_CondorTargetPos[0] = g_CondorUnits[tgt].x;
                    g_CondorTargetPos[1] = g_CondorUnits[tgt].y;
                    CondorAimAtBase(unit);
                } else {
                    unit->flags = 1;
                    unit->state = 0;
                    unit->animFlags = 0;
                    unit->targetX = 0;
                    unit->targetY = 0;
                    unit->unk2D = 0;
                    unit->unk2E = 0;
                    unit->unk3E = 0;
                    unit->unk41 = 0xFF;
                    unit->targetIdx = 0xFF;
                }
            }
        }
        break;

    case 4:
        if (unit->animMode != 6) {
            changed++;
            unit->animMode = 6;
            unit->animFlags |= 4;
        }
        break;

    case 5:
        if (unit->animMode != 1) {
            changed++;
            unit->animMode = 1;
            unit->animFlags |= 1;
        }
        tgt = unit->targetIdx;
        if (tgt != -1) {
            if (unit->state == 3 || unit->state == 5) {
                if (g_CondorUnits[tgt].flags != 0) {
                    g_CondorTargetPos[0] = g_CondorUnits[tgt].x;
                    g_CondorTargetPos[1] = g_CondorUnits[tgt].y;
                    CondorAimAtBase(unit);
                } else {
                    unit->flags = 1;
                    unit->state = 0;
                    unit->animFlags = 0;
                    unit->targetX = 0;
                    unit->targetY = 0;
                    unit->unk2D = 0;
                    unit->unk2E = 0;
                    unit->unk3E = 0;
                    unit->unk41 = 0xFF;
                    unit->targetIdx = 0xFF;
                }
            }
        }
        break;
    }

    if (changed != 0) {
        CondorResetUnitAnim(unit);
    }
}
