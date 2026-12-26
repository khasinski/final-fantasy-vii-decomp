#ifndef RETAIL_MAGIC_ATOMIC_H
#define RETAIL_MAGIC_ATOMIC_H

#include "effect.h"

#define LARGE_BURST 4 // the kind that is drawn twice as large

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // of the attack: where the caster is; nothing reads it
    SVECTOR velocity; // of the attack: where the target is; of a bolt or orb: its rotation; of the ball: its speed
    s16 angle;        // of an orb: on its circle
    s16 kind;
    s16 scale; // of the bolt: its length; of an orb: its size
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicAtomicEffect;

extern MagicAtomicEffect g_BattleEffectSlots[];
extern MATRIX g_MagicDirection;

void MagicDrawBurst(void);
void MagicDrawBolt(void);
void MagicDrawOrb(void);
void MagicDrawLight(void);
void MagicDrawBlast(void);
void MagicDrawLightning(void);
void MagicDrawPillar(void);
void MagicDrawBall(void);
void MagicDrawFloor(void);

#endif
