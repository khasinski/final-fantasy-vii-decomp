//! PSYQ=3.3

#include <common.h>

typedef struct {
    u16 flags;
    u8 state;
    u8 order;
    u8 subState;
    u8 pad5[33];
    s16 targetX;
    s16 targetY;
    u8 pad2A[3];
    u8 unk2D;
    u8 unk2E;
    u8 unk2F;
    u8 pad30[16];
    u8 targetSlot;
    u8 unk41;
    u8 pad42[54];
} CondorUnit;

extern CondorUnit g_CondorUnits[];
extern u8 g_CondorOrderType;
extern s16 g_CondorOrderStatus;
extern s16 g_CondorOrderTarget;
extern s16 g_CondorNearbyCount;
extern u8 g_CondorSelectedTarget;

void CondorFindOrderTargets(void* arg);
void CondorSortOrderTargets(void);
void CondorApplyUnitState(CondorUnit* unit);

void CondorSetUnitOrder(s32 unitIdx) {
    CondorUnit* unit = &g_CondorUnits[unitIdx];

    unit->order = g_CondorOrderType;
    g_CondorOrderStatus = 0;

    switch (g_CondorOrderType) {
        case 0:
        case 1:
            CondorFindOrderTargets(&g_CondorOrderTarget);
            if (g_CondorNearbyCount >= 2) {
                CondorSortOrderTargets();
            }
            if (g_CondorOrderStatus != 2) {
                unit->state = 3;
                unit->subState = 3;
                unit->targetSlot = g_CondorSelectedTarget;
                CondorApplyUnitState(unit);
            }
            break;

        case 2:
            CondorFindOrderTargets(&g_CondorOrderTarget);
            if (g_CondorNearbyCount >= 2) {
                CondorSortOrderTargets();
            }
            if (g_CondorOrderStatus != 2) {
                unit->state = 5;
                unit->subState = 5;
                unit->targetSlot = g_CondorSelectedTarget;
                CondorApplyUnitState(unit);
            }
            break;

        case 3:
            unit->state = 1;
            unit->subState = 1;
            unit->targetSlot = g_CondorSelectedTarget;
            CondorApplyUnitState(unit);
            unit->unk41 = 0xFF;
            unit->unk2D = 0;
            unit->unk2E = 0;
            unit->unk2F = 0;
            unit->targetSlot = 0xFF;
            unit->flags &= 0xD3;
            break;

        case 4:
            unit->state = 0;
            unit->subState = 0;
            unit->targetX = 0;
            unit->targetY = 0;
            unit->targetSlot = 0xFF;
            break;

        case 5:
            unit->state = 6;
            unit->subState = 9;
            CondorApplyUnitState(unit);
            unit->targetSlot = 0xFF;
            break;

        case 6:
            unit->state = 7;
            unit->subState = 17;
            CondorApplyUnitState(unit);
            unit->targetSlot = 0xFF;
            break;
    }
}
