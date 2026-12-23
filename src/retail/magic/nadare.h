#ifndef MAGIC_NADARE_H
#define MAGIC_NADARE_H

#include "model_prims_scatter.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the update: the targets' centre
    s16 pad14[4];
    s16 caster;
    s16 pad1E;
} MagicAvalancheEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SHARD_COUNT 36
#define FALL_FRAME 30
#define ICE_FRAMES 60
#define WAVE_FRAMES 50
#define UPDATE_FRAMES 100

extern MagicAvalancheEffect g_BattleEffectSlots[];
extern s16 g_MagicSide; // 1, or -1 when the targets are on the other side

void MagicSortShards(void);
void MagicDropShards(void);
void MagicDrawIce(void);
void MagicDrawSnow(void);
void MagicDrawImpact(void);

void MagicDrawWave(void);

#endif
