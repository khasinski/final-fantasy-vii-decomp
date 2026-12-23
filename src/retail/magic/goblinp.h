#ifndef RETAIL_MAGIC_GOBLINP_H
#define RETAIL_MAGIC_GOBLINP_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SPARK_COUNT 222
#define SPARKS_PER_BURST 18

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 spread;
    s16 lift;
    s16 height;
    s16 speed;
    s16 acceleration;
    s16 kind; // of a star; of a burst: its first spark
    s16 pad1A[3];
} MagicPunchEffect;

typedef struct {
    SVECTOR pos;
    SVECTOR tail; // the other end of the line, from pos
    SVECTOR velocity;
} MagicSpark;

extern MagicPunchEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern s32 g_MagicSparkCount; // the next free spark
extern MagicSpark g_MagicSparks[SPARK_COUNT];

void MagicDrawStar(void);
void MagicDrawSparks(void);
void MagicDrawHit(void);
void MagicUpdatePunch(void);
void MagicSelectPage(void);

#endif
