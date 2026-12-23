#ifndef RETAIL_MAGIC_BACUME_H
#define RETAIL_MAGIC_BACUME_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define TRAIL_COUNT 200

// Two points of a path one frame apart.
typedef struct {
    s16 active;
    s16 frame;
    SVECTOR from;
    SVECTOR to;
} MagicTrail;

// The path from the caster to the target, its mouth, or something that the mouth draws in.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR offset; // from the mouth, before the rotation; of the path: where the target is
    SVECTOR rotation;
    s16 target;
    s16 caster;
} MagicSuctionEffect;

extern MagicSuctionEffect g_BattleEffectSlots[];
extern MagicTrail g_MagicTrails[TRAIL_COUNT];

s32 MagicDrawTrails(void);
MagicTrail* MagicAddTrail(void);
void MagicDrawSpark(void);
void MagicUpdateStreak(void);
void MagicDrawMouth(void);

#endif
