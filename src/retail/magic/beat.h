#ifndef RETAIL_MAGIC_BEAT_H
#define RETAIL_MAGIC_BEAT_H

#include "effect.h"

// A ring of light settles over the target, sparks rain down, then dust bursts out from under it.
typedef struct {
    s16 startFrame; // of what is only updated: the target
    s16 frame;
    SVECTOR pos;
    union {
        SVECTOR velocity; // of the dust
        struct {
            s16 pad0;
            s16 angle; // around the target
            s16 roll;
            s16 pad6;
        } turn;
    } u;
    s16 size;
    s16 depth;
    s16 pad18[4];
} MagicLightEffect;

extern MagicLightEffect g_BattleEffectSlots[];

void MagicUpdateSounds(void);
void MagicSpawnLight(s32 target, s32 caster);

#endif
