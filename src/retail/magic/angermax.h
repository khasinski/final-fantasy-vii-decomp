#ifndef MAGIC_ANGERMAX_H
#define MAGIC_ANGERMAX_H

#include "effect.h"
#include "attack_target.h"
#include "work_types.h"

// Angermax: the gun arm flashes for each of the hits, and sparks fly off the targets.
typedef struct {
    s16 startFrame; // of the sequence of hits: the index of the next one; of the light on the ground: dim
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR color;
    s16 depthBias;
    s16 pad1A[3];
} MagicAngermaxEffect;

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    SVECTOR vector;
    MATRIX matrix;
} MagicHitWork;

extern MagicAngermaxEffect g_BattleEffectSlots[];
extern MagicHitWork* g_MagicHitWork;
extern VectorWork* g_MagicFloorWork;
extern s32 g_MagicTargets;
extern SpriteAnim g_MagicExplosionFrames;

void MagicDrawSpark(void);

#endif
