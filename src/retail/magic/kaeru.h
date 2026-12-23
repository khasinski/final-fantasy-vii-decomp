#ifndef MAGIC_KAERU_H
#define MAGIC_KAERU_H

#include "effect.h"

#define TARGET_COUNT 10
#define PUFF_COUNT 222
#define PUFFS_PER_FRAME 4
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius; // of a star: its scale
    s16 width;
    s16 height; // of a star: its angle on the circle
    s16 spin;
    s16 distance; // of the puffs: their scale
    s16 distanceStep;
    s16 firstPuff;
    s16 pad1A[3];
} MagicFrogEffect;

extern MagicFrogEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern s32 g_MagicNextPuff;

void MagicUpdatePuffs(void);
void MagicUpdateStars(void);
void MagicBeginAnimation(void);

#endif
