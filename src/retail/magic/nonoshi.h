#ifndef MAGIC_NONOSHI_H
#define MAGIC_NONOSHI_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 angle;
    s16 letter;
    s16 radius;
    s16 scale;
    s16 pitch; // of the path: the target
    s16 pad1E;
} MagicCurseEffect;

#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define SHARD_COUNT 128
#define LETTER_COUNT 5

extern MagicCurseEffect g_BattleEffectSlots[];
extern MagicCurseEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern s32* g_MagicLetterModels[LETTER_COUNT];

void MagicRandomOffset(s32 low, s32 range, SVECTOR* offset);
void MagicInitShards(void);

#endif
