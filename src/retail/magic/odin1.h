#ifndef MAGIC_ODIN1_H
#define MAGIC_ODIN1_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

// A drop of the rain or a puff of the smoke.
typedef struct MagicParticle {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

extern MagicOdinEffect g_BattleEffectSlots[];

#endif
