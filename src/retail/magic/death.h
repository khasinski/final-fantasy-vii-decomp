#ifndef RETAIL_MAGIC_DEATH_H
#define RETAIL_MAGIC_DEATH_H

#include "effect.h"

#define DEATH_BLADES 16
#define DEATH_SLASHES 8 // of the blades a swing keeps
#define DEATH_SKULLS 144

// The two ends of the scythe's blade in one frame.
typedef struct {
    SVECTOR grip;
    SVECTOR tip; // pad: in use
    VECTOR direction;
} MagicDeathBlade;

extern MagicDeathBlade g_MagicDeathBlades[DEATH_BLADES];
extern s32 g_MagicDeathBladeWrite;
extern s32 g_MagicDeathBladeRead;
extern s32 g_MagicDeathBladeCount;
extern SVECTOR g_MagicDeathPos;

void MagicUpdateDeathTrail(s32 swinging);
void MagicUpdateDeathFan(s32 swinging);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);

#endif
