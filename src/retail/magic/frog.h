#ifndef MAGIC_FROG_H
#define MAGIC_FROG_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 height;
    s16 pad16[3];
    s16 target;
    s16 pad1E;
} MagicFrogEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicFrogEffect g_BattleEffectSlots[];

void MagicUpdatePath(void);

#endif
