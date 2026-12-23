#ifndef RETAIL_MAGIC_SHOWER_H
#define RETAIL_MAGIC_SHOWER_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 radius;
    s16 scale;   // of the thread: its speed
    s16 picture; // of a burst: its kind
    s16 target;
    s16 caster;
} MagicShowerEffect;

extern MagicShowerEffect g_BattleEffectSlots[];

void MagicDrawRing(void);
void MagicUpdateThread(void);

#endif
