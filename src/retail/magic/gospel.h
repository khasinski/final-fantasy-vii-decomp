#ifndef MAGIC_GOSPEL_H
#define MAGIC_GOSPEL_H

#include "effect.h"

#define PARTICLE_COUNT 300

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles;
    s16 size;
    s16 pad16;
    s16 spin;
    s16 pad1A[3];
} MagicGospelEffect;

typedef void (*MagicParticleTask)(MagicParticle*);

extern MagicGospelEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;

MagicParticle* MagicAddParticle(MagicParticleTask task);

#endif
