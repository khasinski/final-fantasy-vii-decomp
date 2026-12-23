#ifndef MAGIC_BERSERK_H
#define MAGIC_BERSERK_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// The length of the first stage, here empty.
#define FADE_IN_FRAMES 0

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR velocity;
    s16 depth;
    s16 pad1A[3];
} MagicBerserkEffect;

extern MagicBerserkEffect g_BattleEffectSlots[];

void MagicDrawFlame(void);
void MagicDrawFace(void);
void MagicDrawSteam(void);

#endif
