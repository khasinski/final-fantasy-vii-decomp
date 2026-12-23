#ifndef RETAIL_MAGIC_SHOT_H
#define RETAIL_MAGIC_SHOT_H

#include "effect.h"

// A glowing ball with a tail, and the ring where it hits (koudan1, koudan2).

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the effect itself keeps the target's place here
    s16 pad14[2];
    s16 size;
    s16 picture;
    s16 target;
    s16 caster;
} MagicShotEffect;

// Frames that the ball takes to the target.
#define SHOT_FLIGHT 20
#define SHOT_FLIGHT_TRIPLE 15

extern MagicShotEffect g_BattleEffectSlots[];

void MagicDrawShot(void);
void MagicDrawHitRing(void);

#endif
