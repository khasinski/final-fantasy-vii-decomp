#ifndef RETAIL_MAGIC_ATOMIC_H
#define RETAIL_MAGIC_ATOMIC_H

#include "effect.h"

#define LARGE_PUFF 4 // the kind that is drawn twice as large

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of a bolt or sparkle: its rotation
    s16 angle;
    s16 kind;
    s16 scale;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicAtomicEffect;

extern MagicAtomicEffect g_BattleEffectSlots[];
extern MATRIX g_MagicDirection;

void MagicDrawPuff(void);
void MagicDrawBolt(void);
void MagicDrawSparkle(void);
void MagicDrawLight(void);
void MagicDrawBlast(void);
void MagicDrawSpark(void);
void MagicDrawPillar(void);
void MagicDrawBall(void);
void MagicDrawSky(void);

#endif
