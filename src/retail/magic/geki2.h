#ifndef RETAIL_MAGIC_GEKI2_H
#define RETAIL_MAGIC_GEKI2_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern s32 g_MagicDustFrameCount; // of its animation

void MagicDrawDome(void);
void MagicDrawDust(void);
void MagicDrawSpark(void);
void MagicDrawColumn(void);
void MagicDrawRing(void);
void MagicDrawCrack(void);

#endif
