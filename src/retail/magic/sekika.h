#ifndef MAGIC_SEKIKA_H
#define MAGIC_SEKIKA_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 pad14;
    s16 angle;
    s16 radius;
    s16 type;
    s16 target;
    s16 pad1E;
} MagicStoneEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SHARD_COUNT 128
#define BREAK_FRAME 30

extern MagicStoneEffect g_BattleEffectSlots[];

void MagicDrawOrbitSpark(void);
void MagicDrawDust(void);
void MagicInitShards(void);
void MagicMoveShards(void);
void MagicUpdatePath(void);

#endif
