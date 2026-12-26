#ifndef MAGIC_ELEVATOR_H
#define MAGIC_ELEVATOR_H

#include "effect.h"

// A volley sweeps the glass lift: a shot that hits breaks the round wall where it enters and where it leaves, and
// splinters fall from both holes.
#define SPLINTER_COUNT 600
#define VOLLEY_FRAMES 45

typedef struct {
    s16 life; // 0: free
    s16 pad2;
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR angles;
    SVECTOR spin;
} MagicSplinter;

extern SVECTOR g_MagicLiftCenter;
extern MagicSplinter g_MagicSplinters[SPLINTER_COUNT];
extern SVECTOR g_MagicGunPos;
extern s32 g_MagicWallDistance; // from the middle to the gun, squared, less the squared radius of the lift, >> 12
extern s32 g_MagicGunX;         // the gun from the middle of the lift
extern s32 g_MagicGunZ;

#endif
