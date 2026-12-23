//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct VahamutStreakSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[4];
    s16 speed;
    s16 pad16[5];
} VahamutStreakSlot;

extern VahamutStreakSlot g_BattleEffectSlots[];
extern MATRIX g_MagicVahamutStreakMat;
extern void MagicVahamutStreak(void);

void MagicVahamutSpawnStreaks(void) {
    VahamutStreakSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    VahamutStreakSlot* child;
    SVECTOR* src;
    VECTOR* dst;
    long* flag;
    s32 i;

    if (g_BattlePaused != 0) {
        return;
    }

    src = (SVECTOR*)0x1F800000;
    dst = (VECTOR*)0x1F800008;
    flag = (long*)0x1F800018;

    SetRotMatrix(&g_MagicVahamutStreakMat);
    SetTransMatrix(&g_MagicVahamutStreakMat);

    i = 0x200;
    i += (i * slot->frame) & 0xFF;
    while (i >= 0x100) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicVahamutStreak)];
        src->vx = (rand() % 8000) - 4000;
        src->vy = (rand() % 4000) - 4000;
        src->vz = (rand() % 10000) + 5000;
        RotTrans(src, dst, flag);
        child->pos.vx = dst->vx;
        child->pos.vy = dst->vy;
        child->pos.vz = dst->vz;
        child->speed = (rand() % 14336) + 12288;
        i -= 0x100;
    }

    slot->frame++;
    if (slot->frame >= 15) {
        slot->state = -1;
    }
}
