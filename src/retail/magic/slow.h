#ifndef RETAIL_MAGIC_SLOW_H
#define RETAIL_MAGIC_SLOW_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} MagicClockEffect;

extern MagicClockEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern MATRIX g_MagicMatrix;

void MagicDrawClock(void);

#endif
