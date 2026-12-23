#ifndef MAGIC_BIOGA1_H
#define MAGIC_BIOGA1_H

#include "effect.h"

// Poison boils up in a dome over the target, while gas in four swaying layers and bubbles rise
// from it.
typedef struct {
    s16 startFrame; // of a layer: which one
    s16 frame;
    s16 target;
    s16 pad6;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 pad14[6];
} MagicPoisonEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DOME_VERTEX_COUNT 326
#define SHADE_COUNT 15

extern MagicPoisonEffect g_BattleEffectSlots[];

void MagicDrawLayer(void);
void MagicDrawDome(void);

#endif
