#ifndef RETAIL_MAGIC_SHOT_H
#define RETAIL_MAGIC_SHOT_H

#include "effect.h"
#include "hit_draw.h"

// A star with a lens flare that flies to the target, and the disc of light where it hits (koudan1, koudan2).

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the update: the target's place
    s16 pad14[2];
    s16 size;
    s16 picture; // of an orb: its colour; of a spark: its animation
    s16 target;
    s16 pad1E;
} MagicShotEffect;

// Frames that the shot takes to the target.
#define SHOT_FLIGHT 20
#define SHOT_FLIGHT_TRIPLE 15

extern MagicShotEffect g_BattleEffectSlots[];

void MagicDrawShot(void);

#endif
