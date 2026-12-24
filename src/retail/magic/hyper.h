#ifndef MAGIC_HYPER_H
#define MAGIC_HYPER_H

#include "model_prims_scatter.h"

// The Hyper Jump of Cid: where he lands, a dome of light swells and bursts.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR angles; // of a petal; of a puff: its velocity
    s16 turn;
    s16 pad16;
    s16 height;
    s16 type; // of a ring: its model; of a petal: 1 or -1, to which side it sways first
    s16 pad1C;
    s16 caster; // who jumps, only in the attack and the trail
} MagicJumpEffect;

#define SHARD_COUNT 176
#define VERTEX_COUNT 114
#define RING_FRAMES 20
#define PETAL_FRAMES 40
#define SHELL_FRAMES 20
#define SHARD_FRAMES 20
#define TRAIL_FRAMES 6

extern MagicJumpEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];

void MagicInitShards(void);
void MagicMoveShards(void);

void MagicDrawShards(void);
void MagicDrawPuff(void);
void MagicDrawRing(void);
void MagicDrawPetal(void);
void MagicDrawShell(void);

#endif
