//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

extern Bushin2Effect g_BattleEffectSlots[];

// Draws the drops until the flash is over.
void MagicUpdateDrops(void) {
    Bushin2Effect* effect = CURRENT_EFFECT;
    MagicDrop* drop = g_MagicDrops;

    for (g_MagicDropIndex = 0; g_MagicDropIndex < DROP_COUNT; g_MagicDropIndex++, drop++) {
        if (drop->startFrame == 1) {
            MagicDrawDrop();
            if (drop->startFrame == EFFECT_DONE) {
                drop->frame = 0;
                drop->startFrame = 0;
            }
        }
    }
    if (g_MagicDone == 1) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Marks all drops as free and starts their task.
void MagicInitDrops(void) {
    MagicDrop* drop = g_MagicDrops;
    s16 i;

    for (i = 0; i < DROP_COUNT; i++) {
        drop->startFrame = drop->frame = 0;
        drop++;
    }
    BattleEffectRegister(MagicUpdateDrops);
}

// The index of a free drop. When there is none, a sound plays and the result is not set.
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
