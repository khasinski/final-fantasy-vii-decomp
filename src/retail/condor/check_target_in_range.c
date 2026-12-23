//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ u8 flags2;
    /* 0x05 */ u8 pad05[0x0F];
    /* 0x14 */ u8 range;
    /* 0x15 */ u8 pad15[0x0D];
    /* 0x22 */ u8 hitW;
    /* 0x23 */ u8 hitH;
    /* 0x24 */ u8 pad24[0x06];
    /* 0x2A */ u8 state;
    /* 0x2B */ u8 pad2B[0x11];
    /* 0x3C */ u8 unk3C;
    /* 0x3D */ u8 unk3D;
    /* 0x3E */ s16 unk3E;
    /* 0x40 */ u8 targetIdx;
    /* 0x41 */ u8 pad41[0x07];
    /* 0x48 */ u16 x;
    /* 0x4A */ u16 y;
    /* 0x4C */ u16 z;
    /* 0x4E */ u8 pad4E[0x2A];
} CondorUnit;

typedef struct {
    /* 0x00 */ CondorUnit* unit;
    /* 0x04 */ s16 dist;
    /* 0x06 */ s16 pad06;
} CondorHitEntry;

extern CondorUnit g_CondorUnits[];
extern CondorHitEntry g_CondorHitList[];
extern s16 g_CondorHitCount;

void CondorFindNearestHit(CondorUnit* tmp, s32 start, s32 end);
s16 CondorTryAttack(CondorUnit* unit, s32 targetIdx);
void CondorInitAnim(CondorUnit* unit);

s32 CondorCheckTargetInRange(CondorUnit* unit) {
    CondorUnit tmp;
    s16 i;

    tmp.x = unit->x;
    tmp.y = unit->y;
    tmp.z = unit->z;
    tmp.hitW = tmp.hitH = unit->range;

    if (unit - g_CondorUnits < 20) {
        CondorFindNearestHit(&tmp, 20, 40);
    } else {
        CondorFindNearestHit(&tmp, 0, 20);
    }

    if (g_CondorHitCount != 0) {
        for (i = 0; i < g_CondorHitCount; i++) {
            if (g_CondorHitList[i].unit == &g_CondorUnits[unit->targetIdx]) {
                if (CondorTryAttack(unit, unit->targetIdx) == 1) {
                    unit->state = 2;
                    unit->flags2 |= 0x80;
                    unit->unk3E = unit->unk3C;
                    CondorInitAnim(unit);
                    return 1;
                }
            }
        }
    }

    unit->unk3E = unit->unk3D;
    return 0;
}
