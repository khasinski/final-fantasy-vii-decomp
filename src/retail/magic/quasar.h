#ifndef RETAIL_MAGIC_QUASAR_H
#define RETAIL_MAGIC_QUASAR_H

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
} MagicQuasarEffect;

extern MagicQuasarEffect g_BattleEffectSlots[];
extern MATRIX g_MagicDirection;
extern s16 g_MagicDistance;

void MagicDrawBolt(void);
void MagicDrawStorm(void);
void MagicDrawDust(void);
void MagicDrawRock(void);

#endif
