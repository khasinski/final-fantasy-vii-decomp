#ifndef MAGIC_DEJON_H
#define MAGIC_DEJON_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 target;
    s16 pad18[4];
} MagicHeartEffect;

extern MagicHeartEffect g_BattleEffectSlots[];
extern s32 g_MagicTargetMask;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u16 g_MagicPalettes[15][16];

#endif
