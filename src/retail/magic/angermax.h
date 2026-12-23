#ifndef MAGIC_ANGERMAX_H
#define MAGIC_ANGERMAX_H

#include "effect.h"

// Angermax: the weapon glows at each of the hits on the targets, and sparks fly off.
typedef struct {
    s16 startFrame; // of the sequence of hits: the index of the next one
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR color;
    s16 depthBias;
    s16 pad1A[3];
} MagicSlashEffect;

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    SVECTOR vector;
    MATRIX matrix;
} MagicHitWork;

extern MagicSlashEffect g_BattleEffectSlots[];
extern MagicHitWork* g_MagicHitWork;
extern s32 g_MagicCaster;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicDrawSpark(void);

#endif
