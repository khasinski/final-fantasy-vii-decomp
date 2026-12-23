//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut2Smoke2Slot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[6];
    s16 scale;
    s16 pad1A[3];
} Vahamut2Smoke2Slot;

extern Vahamut2Smoke2Slot g_BattleEffectSlots[];

extern void MagicVahamut2Smoke2Tick(void);
extern void MagicVahamut2RimPoint(SVECTOR* out);

void MagicVahamut2SpawnSmoke2(void) {
    Vahamut2Smoke2Slot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    Vahamut2Smoke2Slot* child;
    s32 rate;

    if (g_BattlePaused != 0) {
        return;
    }

    rate = 0x400;
    rate += (rate * slot->frame) & 0xFF;
    while (rate >= 0x100) {
        rate -= 0x100;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicVahamut2Smoke2Tick)];
        MagicVahamut2RimPoint(&child->pos);
        child->scale = rand() % 0x3000 + 0x5000;
    }

    slot->frame++;
    if (slot->frame >= 4) {
        slot->state = -1;
    }
}
