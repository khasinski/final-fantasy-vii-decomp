#ifndef MAGIC_AWA_H
#define MAGIC_AWA_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SPARK_COUNT 200

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the beam: its rotation
    s16 angle;
    s16 phase;
    s16 length;
    s16 growth;
    s16 target;
    s16 pad1E;
} MagicBubbleEffect;

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicBubbleEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern u_long g_MagicTexture[];

void MagicSpawnPath(s32 target, s32 caster);

#endif
