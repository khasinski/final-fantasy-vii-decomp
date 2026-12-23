#ifndef RETAIL_MAGIC_SHOWER_H
#define RETAIL_MAGIC_SHOWER_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 radius;
    s16 scale;   // of the thread: the speed of its orbs
    s16 picture; // of a burst: its kind
    s16 target;
    s16 caster;
} MagicShowerEffect;

extern MagicShowerEffect g_BattleEffectSlots[];

void MagicDrawRing(void);
void MagicUpdateThread(void);

#endif
