#ifndef RETAIL_MAGIC_TSURARA_H
#define RETAIL_MAGIC_TSURARA_H

#include "effect.h"

// Icicles fall around the target and burst into chips.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the whole effect: where the target is
    s16 picture;
    s16 yaw;
    s16 pitch;
    s16 target;
    s16 pad1C[2];
} MagicTsuraraEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicTsuraraEffect g_BattleEffectSlots[];
extern MagicTsuraraEffect g_BattleDetachedSlots[];

void MagicDrawDrift(void);
void MagicSelectPage(void);
void MagicDrawChip(void);
void MagicDrawIcicle(void);

#endif
