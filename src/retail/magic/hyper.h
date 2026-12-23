#ifndef MAGIC_HYPER_H
#define MAGIC_HYPER_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles; // or the velocity
    s16 turn;
    s16 pad16;
    s16 height;
    s16 type; // or the side a petal leans to
    s16 pad1C;
    s16 target; // of the attack: the caster, who throws the bottle down
} MagicBottleEffect;

#define SHARD_COUNT 176
#define VERTEX_COUNT 114
#define RING_FRAMES 20
#define PETAL_FRAMES 40
#define SHELL_FRAMES 20
#define SHARD_FRAMES 20
#define TRAIL_FRAMES 6
#define UPDATE_FRAMES 100

extern MagicBottleEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];

void MagicInitShards(void);
void MagicMoveShards(void);

void MagicDrawShards(void);
void MagicDrawSpark(void);
void MagicDrawRing(void);
void MagicDrawPetal(void);
void MagicDrawShell(void);

#endif
