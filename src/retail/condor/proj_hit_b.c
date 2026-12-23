//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x10];
    /* 0x12 */ u8 atk;
    /* 0x13 */ u8 pad13[0x05];
    /* 0x18 */ u16 unk18;
    /* 0x1A */ u16 pad1A;
    /* 0x1C */ u16 invulnTimer;
    /* 0x1E */ u8 pad1E[0x10];
    /* 0x2E */ u8 damage;
    /* 0x2F */ u8 pad2F[0x14];
    /* 0x43 */ u8 unitClass;
} CondorUnit;

typedef struct {
    /* 0x00 */ CondorUnit* unit;
    /* 0x04 */ s32 dist;
} CondorOverlap;

extern CondorOverlap g_CondorOverlaps[];
extern s16 g_CondorOverlapCount;

void CondorFindOverlaps(CondorUnit* unit, s32 startIdx, s32 endIdx);
void CondorApplyDamage(CondorUnit* target);

s32 CondorProjCheckHitB(CondorUnit* proj) {
    s16 i;
    CondorUnit* target;
    u8* table;
    u8 mult;
    u8 dmg;

    CondorFindOverlaps(proj, 0, 20);
    if (g_CondorOverlapCount == 0) {
        return 0;
    }

    for (i = 0; i < g_CondorOverlapCount; i++) {
        target = g_CondorOverlaps[i].unit;
        if ((target->flags & 0x10) == 0) {
            target->flags |= 0x10;
            if (target->invulnTimer == 0) {
                target->invulnTimer = 40;
            }
            table = (u8*)(*(u16*)0x80180018 + 0x80180000);
            target->unk18 = 0;
            mult = table[proj->unitClass * 20 + target->unitClass];
            if (mult != 0) {
                dmg = (proj->atk * mult) / 100;
            } else {
                dmg = 0;
            }
            target->damage = dmg;
            CondorApplyDamage(target);
            return 1;
        }
    }

    return 0;
}
