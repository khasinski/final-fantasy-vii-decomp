#ifndef RETAIL_MAGIC_TSURARA_H
#define RETAIL_MAGIC_TSURARA_H

#include "effect.h"
#include "hit_draw.h"

// Icicles fall around the target and burst into snowflakes.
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

extern MagicTsuraraEffect g_BattleEffectSlots[];
extern MagicTsuraraEffect g_BattleDetachedSlots[];

void MagicDrawFlake(void);
void MagicDrawIcicle(void);

#endif
