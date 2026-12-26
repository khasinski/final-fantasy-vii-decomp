#ifndef MAGIC_TBREATH_H
#define MAGIC_TBREATH_H

#include "effect.h"
#include "hit_draw.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles; // of a bolt
    s16 roll;       // of a shard
    s16 kind;       // which picture, model or animation
    s32 pad18[2];
} MagicBreathEffect;

#define BURST_FRAMES 28
#define BALL_FRAMES 30
#define BLAST_FRAMES 20
#define UPDATE_FRAMES 70

extern MagicBreathEffect g_BattleEffectSlots[];
extern MagicBreathEffect g_BattleDetachedSlots[];
extern s16 g_MagicSparkPictures[BURST_FRAMES];
extern s32 g_MagicBlastUpperRing[];

void MagicDrawSpark(void);
void MagicDrawBall(void);

#endif
