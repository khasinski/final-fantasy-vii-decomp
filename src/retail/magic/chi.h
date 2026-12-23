#ifndef MAGIC_CHI_H
#define MAGIC_CHI_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[9];
    s16 caster;
} MagicDashEffect;

extern MagicDashEffect g_BattleEffectSlots[];

#define ROUND_COUNT 10
extern s16 g_MagicRoundFrames[ROUND_COUNT + 2];
extern s16 g_MagicHitFrames[ROUND_COUNT];

#endif
