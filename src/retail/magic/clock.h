#ifndef MAGIC_CLOCK_H
#define MAGIC_CLOCK_H

#include "effect.h"

// The face, a rim or a hand of the clock that stands in front of a target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle; // around the axis of the clock
    s16 heading;
    s16 distance; // in front of the target
    s16 approach; // how much closer to the target a rim or a hand comes in each of the last frames
    s16 scale;
    s16 growth;
    s16 maxScale;
    s16 shrink;
    s16 target;
    s16 pad;
} MagicClockEffect;

#define HAND_IMAGES 4
#define CLOCK_STRIKE_FRAME 25 // the target is hit; the clock turns and shrinks from here on
#define CLOCK_FRAMES 35

extern MagicClockEffect g_BattleEffectSlots[];
extern s16 g_MagicClockTrailAngles[HAND_IMAGES];
extern s16 g_MagicClockTrailFades[HAND_IMAGES];

#endif
