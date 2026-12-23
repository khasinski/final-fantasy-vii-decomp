//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

extern void MagicUpdateBushinPool(void);

void MagicInitBushinPool(void) {
    Bushin2PoolSlot* p = g_MagicPool;
    s16 i;

    for (i = 0; i < 200; i++) {
        p->state = p->frame = 0;
        p++;
    }
    BattleEffectRegister(MagicUpdateBushinPool);
}

s16 MagicAllocBushinPart(void) {
    Bushin2PoolSlot* p = g_MagicPool;
    s16 i;

    for (i = 0; i < 200; i++, p++) {
        if (p->state == 0) {
            p->state = 1;
            return i;
        }
    }
    BattlePlaySoundAtActor(6, -1, 0x40);
}
