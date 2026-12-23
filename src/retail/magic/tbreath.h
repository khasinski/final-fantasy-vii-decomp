#ifndef MAGIC_TBREATH_H
#define MAGIC_TBREATH_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles;
    s16 roll;
    s16 type;
    s32 pad18[2];
} MagicBreathEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define PILLAR_FRAMES 28
#define FLASH_FRAMES 32
#define BALL_FRAMES 30
#define DEBRIS_FRAMES 15
#define BLAST_FRAMES 20
#define UPDATE_FRAMES 70

extern MagicBreathEffect g_BattleEffectSlots[];
extern MagicBreathEffect g_BattleDetachedSlots[];

void MagicDrawFlash(void);
void MagicDrawPillar(void);
void MagicDrawSpark(void);
void MagicDrawBall(void);

#endif
