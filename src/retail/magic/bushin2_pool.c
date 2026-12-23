//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

void MagicInitDrops(void) {
    MagicDrop* drop = g_MagicDrops;
    s16 i;

    for (i = 0; i < DROP_COUNT; i++) {
        drop->startFrame = drop->frame = 0;
        drop++;
    }
    BattleEffectRegister(MagicUpdateDrops);
}

s16 MagicAllocDrop(void) {
    MagicDrop* drop = g_MagicDrops;
    s16 i;

    for (i = 0; i < DROP_COUNT; i++, drop++) {
        if (drop->startFrame == 0) {
            drop->startFrame = 1;
            return i;
        }
    }
    BattlePlaySoundAtActor(6, -1, AKAO_PAN_CENTER);
}
