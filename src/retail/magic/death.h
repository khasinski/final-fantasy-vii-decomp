#ifndef RETAIL_MAGIC_DEATH_H
#define RETAIL_MAGIC_DEATH_H

#include "effect.h"

#define DEATH_BLADES 16
#define DEATH_SLASHES 8 // of the blades a swing keeps
#define DEATH_POINTS 9  // along a blade
#define DEATH_SKULLS 144

// The two ends of the scythe's blade in one frame.
typedef struct {
    SVECTOR grip;
    SVECTOR tip; // pad: in use
    VECTOR direction;
} MagicDeathBlade;

enum { TRAIL_COLOR, TRAIL_FADED, TRAIL_LAST_FADED };

// Works out the trail between two blades, in the scratchpad.
typedef struct {
    s32 pad0;
    s32 depthCue;
    s32 depth;
    s32 flag;
    SVECTOR grip; // these two relative to the middle of the swing
    SVECTOR tip;
    SVECTOR lastGrip;
    SVECTOR lastTip;
    s32 points[10];
    s32 depths[10];
    s32 lastPoints[10];
    s32 lastDepths[10];
    s32 lastDepth;
    s32 colors[3]; // full, now and before
    s32 gripRadius;
    s32 tipRadius;
    s32 gripStep;
    s32 tipStep;
    MATRIX rotation;
    VECTOR direction;
    VECTOR nextDirection;
    VECTOR axis;
} MagicDeathTrail;

#define DEATH_TRAIL ((MagicDeathTrail*)0x1F800000)

#define DEATH_BLADE_BONE 6

extern MagicDeathBlade g_MagicDeathBlades[DEATH_BLADES];
extern s32 g_MagicDeathBladeWrite;
extern s32 g_MagicDeathBladeRead;
extern s32 g_MagicDeathBladeCount;
extern SVECTOR g_MagicDeathGrip;
extern SVECTOR g_MagicDeathPos;

void MagicGetBonePoint(MATRIX* bone, SVECTOR* point, SVECTOR* out);
void MagicDrawDeathTrail(MagicDeathTrail* trail, s32 step, s32 count);
void MagicUpdateDeathTrail(s32 swinging);
void MagicUpdateDeathFan(s32 swinging);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);

#endif
