#ifndef MAGIC_KAERU_H
#define MAGIC_KAERU_H

#include "effect.h"

#define PUFF_COUNT 222
#define PUFFS_PER_FRAME 4

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius; // of the smoke. Of the circle of stars: the scale of a star
    s16 width;  // of the smoke. Of the circle of stars: its radius
    s16 height;
    s16 pad12;
    s16 scale; // of the puffs
    s16 pad16;
    s16 firstPuff;
    s16 pad1A[3];
} MagicFrogEffect;

// A star moves outwards while it goes round.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // of the centre
    s16 scale;
    s16 pad0E;
    s16 angle;
    s16 spin;
    s16 distance;
    s16 distanceStep;
    s16 pad18[4];
} MagicStarEffect;

extern MagicFrogEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern s32 g_MagicNextPuff;

void MagicUpdatePuffs(void);
void MagicUpdateStars(void);

#endif
