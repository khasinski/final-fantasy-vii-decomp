#ifndef MAGIC_SLDFANG_H
#define MAGIC_SLDFANG_H

#include "effect.h"

#define SPARKS 222

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 size; // or the index of the first spark
    s16 pad16[5];
} MagicFangEffect;

typedef struct {
    s16 hidden;
    s16 pad2;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 size;
} MagicSpark;

extern MagicFangEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARKS];
extern s32 g_MagicNextSpark;
extern s32 g_MagicTarget;

void MagicDrawDust(void);
void MagicDrawSparks(void);

#endif
