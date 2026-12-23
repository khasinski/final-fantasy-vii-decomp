//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 state;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 unk04;
    /* 0x05 */ u8 pad05;
    /* 0x06 */ u16 unitId;
    /* 0x08 */ u16 pad08;
    /* 0x0A */ u16 navTri;
    /* 0x0C */ u8 pad0C[0x07];
    /* 0x13 */ u8 aiType;
    /* 0x14 */ u8 pad14[0x06];
    /* 0x1A */ u16 searchReload;
    /* 0x1C */ u16 pad1C;
    /* 0x1E */ u16 searchTimer;
    /* 0x20 */ u8 pad20[0x04];
    /* 0x24 */ u16 unk24;
    /* 0x26 */ u16 unk26;
    /* 0x28 */ u16 unk28;
    /* 0x2A */ u8 unk2A;
    /* 0x2B */ u8 pad2B[0x02];
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 pad2F[0x0F];
    /* 0x3E */ u16 unk3E;
    /* 0x40 */ u8 targetIdx;
    /* 0x41 */ u8 unk41;
    /* 0x42 */ u8 pad42[0x06];
    /* 0x48 */ s16 posX;
    /* 0x4A */ s16 posY;
    /* 0x4C */ u8 pad4C[0x2C];
} CondorUnit;

typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
} CondorPos;

extern CondorUnit g_CondorUnits[];
extern CondorPos g_CondorGoal;
extern s16 g_CondorOutcome;

s16 CondorCheckBoss(void);
s16 CondorFindTarget(CondorUnit* unit);
void CondorStartPath(CondorUnit* unit);
void CondorAdvancePath(CondorUnit* unit);
void CondorStepMove(CondorUnit* unit);
void CondorUpdateUnitMove(CondorUnit* unit);
void CondorCheckMeleeStart(CondorUnit* unit, s32 idx);

s32 CondorUpdateEnemyUnit(CondorUnit* unit) {
    s16 moved;
    s32 idx;

    if (unit->unitId == 19) {
        if (CondorCheckBoss() == 1) {
            return 0;
        }
    }

    moved = 0;

    switch (unit->state) {
        case 0:
            unit->state = 1;
            unit->unk04 = 1;
            if (unit->unk2A != 0) {
                moved = 1;
                unit->unk2A = 0;
                unit->unk04 = 0;
            }
            break;

        case 1: {
            s16 target;
            if (unit->searchTimer == 0) {
                target = CondorFindTarget(unit);
            } else {
                unit->searchTimer--;
                target = -1;
            }
            if (target == -1) {
                if (unit->unk2A != 1) {
                    moved++;
                    unit->unk2A = 1;
                    unit->unk04 |= 1;
                }
            } else {
                unit->targetIdx = target;
                unit->state = 3;
                unit->unk04 |= 2;
                g_CondorGoal.x = g_CondorUnits[target].posX;
                g_CondorGoal.y = g_CondorUnits[target].posY;
                CondorStartPath(unit);
            }
            break;
        }

        case 2:
            unit->unk04 = 2;
            break;

        case 3:
            if (unit->flags & 0x20) {
                if (unit->targetIdx != 0xFF) {
                    unit->targetIdx = 0xFF;
                    unit->state = 1;
                    unit->searchTimer = unit->searchReload;
                    if (unit->unk24 & 0xFF) {
                        unit->unk24--;
                    }
                    CondorAdvancePath(unit);
                    if (unit->unk28 >= unit->posY) {
                        CondorAdvancePath(unit);
                    }
                }
            } else {
                s32 tidx = unit->targetIdx;
                s16 res;
                if (tidx != -1) {
                    if (g_CondorUnits[tidx].flags != 0) {
                        g_CondorGoal.x = g_CondorUnits[tidx].posX;
                        g_CondorGoal.y = g_CondorUnits[tidx].posY;
                        CondorStartPath(unit);
                        res = tidx;
                    } else {
                        res = -2;
                        unit->flags = 1;
                        unit->state = 0;
                        unit->unk04 = 0;
                        unit->unk26 = 0;
                        unit->unk28 = 0;
                        unit->unk2D = 0;
                        unit->unk2E = 0;
                        unit->unk3E = 0;
                        unit->unk41 = 0xFF;
                        unit->targetIdx = 0xFF;
                    }
                } else {
                    res = -1;
                }
                if (res == -2) {
                    if (unit->unk24 & 0xFF) {
                        unit->unk24--;
                    }
                    CondorAdvancePath(unit);
                    if (unit->unk28 >= unit->posY) {
                        CondorAdvancePath(unit);
                    }
                }
            }
            break;
    }

    if (moved != 0) {
        CondorStepMove(unit);
    }

    idx = unit - g_CondorUnits;
    if (unit->unk26 | unit->unk28) {
        CondorUpdateUnitMove(unit);
    }

    {
        s8 canDuel = 0;
        switch (unit->aiType) {
            case 1:
            case 2:
            case 5:
            case 6:
            case 7:
                canDuel = 1;
                break;
        }
        if (canDuel) {
            CondorCheckMeleeStart(unit, idx);
        }
    }

    if (unit->navTri >= 204 && unit->navTri < 208 && g_CondorOutcome == 0) {
        g_CondorOutcome = 2;
    }

    return 0;
}
