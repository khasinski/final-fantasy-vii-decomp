#ifndef MAGIC_DAISENP_H
#define MAGIC_DAISENP_H

#include "effect.h"

// A whirlwind wanders over the targets, whirling up dust from the ground on its way.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 size; // of the wind: half the range the dust comes from
    s16 radius;
    s16 rise;
    s16 growth;
    s16 first; // of the wind: how far it sways
    s16 pad1A[3];
} MagicWindEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DUST_COUNT 311
#define DUST_PER_FRAME 4
#define PUFF_FRAMES 11

extern MagicWindEffect g_BattleEffectSlots[];
extern s32 g_MagicWandering;
extern SVECTOR g_MagicDust[DUST_COUNT];
extern SVECTOR g_MagicWindPos;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDust;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicPathSide;
extern VECTOR g_MagicPathStep;

void MagicStart(s32 targets);
void MagicDrawPuff(void);
void MagicDrawDust(void);
void MagicUpdateWind(void);

#endif
