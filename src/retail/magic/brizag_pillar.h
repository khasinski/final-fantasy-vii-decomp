// The pillars of light of brizag and brizag2
#ifndef MAGIC_BRIZAG_PILLAR_H
#define MAGIC_BRIZAG_PILLAR_H

#include "effect.h"

#define PILLAR_COUNT 18
#define PILLAR_SPAWN_FRAMES 4 // the start frames in g_MagicPillars are below this
#define PILLAR_PALETTES 8

// Part of a ring around the middle of the targets. It grows along its arc, then turns, and fades.
typedef struct {
    s16 startFrame; // in the table: when to add it
    s16 frame;
    s16 height; // of the middle
    s16 angle;
    s16 turn;
    s16 segments; // that are drawn
    s16 growth;
    s16 maxSegments;
    s16 segmentAngle;
    s16 duration;
    s16 fadeStart;
    s16 fadeFrames;
    s16 radius;
    s16 halfHeight;
    s16 taper; // the radius of the lower edge is smaller by this, that of the upper edge by twice as much
    s16 palette; // index of its first color
} MagicPillarEffect;

// Copies one of the seven words after startFrame and frame: the original copies a pillar word by word.
#define COPY_EFFECT_WORD(to, from, i) ((s32*)&(to)->height)[i] = ((s32*)&(from)->height)[i]

extern MagicPillarEffect g_MagicPillars[PILLAR_COUNT];
extern s32 g_MagicPillarColors[4 * PILLAR_PALETTES];

#endif
