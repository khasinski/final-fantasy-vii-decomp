//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct VahamutSparkSlot {
    s16 state;
    s16 frame;
    s16 radius;
    s16 step;
    s16 pad8[2];
    SVECTOR rot;
    s16 pad14[6];
} VahamutSparkSlot;

extern VahamutSparkSlot g_BattleEffectSlots[];
extern void MagicVahamutSparkLine(void);

void MagicVahamutSpawnSparks(void) {
    VahamutSparkSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    VahamutSparkSlot* child;
    s32 i;

    if (g_BattlePaused != 0) {
        return;
    }

    i = 0x400;
    i += (i * slot->frame) & 0xFF;
    while (i >= 0x100) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicVahamutSparkLine)];
        child->rot.vx = rand() & 0xFFF;
        child->rot.vy = -1024;
        child->rot.vz = (rand() % 2048) - 1024;
        child->radius = (rand() % 500) + 1000;
        child->step = -child->radius / 10;
        i -= 0x100;
    }

    slot->frame++;
    if (slot->frame >= 30) {
        slot->state = -1;
    }
}
