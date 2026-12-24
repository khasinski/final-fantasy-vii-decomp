#ifndef MAGIC_FROG_H
#define MAGIC_FROG_H

#include "effect.h"

// Four beams swing from the caster to the target and leave smoke there, then a cloud and hits cover its change.
#define SKY_FADE_FRAMES 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 height; // of a beam: its length in the scale of the model; of the path: how high the hits spread
    s16 pad16;
    s16 distance;
    s16 kind;
    s16 target;
    s16 pad1E;
} MagicFrogEffect;

typedef struct {
    SpriteAnim* list[2]; // rising, fading
} MagicSmokeFrames;

extern MagicFrogEffect g_BattleEffectSlots[];
extern MATRIX g_MagicHeading;

void MagicDrawSmoke(void);
void MagicUpdatePath(void);

#endif
