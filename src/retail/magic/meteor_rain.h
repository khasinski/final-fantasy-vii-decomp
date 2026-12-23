#ifndef RETAIL_MAGIC_METEOR_RAIN_H
#define RETAIL_MAGIC_METEOR_RAIN_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: frames to wait before the meteor falls
    SVECTOR velocity; // of the spot of a meteor: vx is its number, vy its target
    s16 pad14[2];
    s16 size;
    s16 growth;
    s16 index; // pool of blasts, next target, frames waited, or the size of a meteor
    s16 pad1E;
} MagicMeteorEffect;

// A model that spins and grows.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 yaw;
    s16 spin;
    s16 width;
    s16 widthGrowth;
    s16 height;
    s16 heightGrowth;
    s16 size;
    s16 growth;
    s16 wait; // frames waited
    s16 pad1E;
} MagicMeteorRing;

extern MagicMeteorEffect g_BattleEffectSlots[];

#define METEOR_SIZE 2560
#define FLIGHT_FRAMES 6

void MagicDrawMeteor(void);

#endif
