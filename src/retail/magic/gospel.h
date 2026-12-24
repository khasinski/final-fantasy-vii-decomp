#ifndef MAGIC_GOSPEL_H
#define MAGIC_GOSPEL_H

#include "effect.h"

#define PARTICLE_COUNT 300

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;    // of a chunk, vx: its distance from the middle, vz: how fast it falls
    SVECTOR angles; // of a flare: how far it flies
    s16 size;
    s16 pad16;
    s16 spin;
    s16 pad1A[3];
} MagicGospelEffect;

// The variables of the chunks, shafts and columns of light, in the scratchpad.
typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicLightWork;

typedef void (*MagicParticleTask)(MagicParticle*);

extern MagicGospelEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern MATRIX g_MagicScene;
extern s32 g_MagicHitTargets;
extern MagicLightWork* g_MagicChunkWork;
extern MagicLightWork* g_MagicShaftWork;
extern MagicLightWork* g_MagicColumnWork;

#define CHUNK_SHAPES 10
extern SVECTOR* g_MagicChunkShapes[CHUNK_SHAPES];

MagicParticle* MagicAddParticle(MagicParticleTask task);

#endif
