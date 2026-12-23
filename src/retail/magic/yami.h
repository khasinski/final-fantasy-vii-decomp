#ifndef RETAIL_MAGIC_YAMI_H
#define RETAIL_MAGIC_YAMI_H

#include "effect.h"

#define FIN_FRAMES 10 // models of the missile, from the folded to the unfolded fins

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 spin; // set at random, not used
    s16 rise;
    s16 target;
    s16 pad1E;
} MagicDarkEffect;

extern MagicDarkEffect g_BattleEffectSlots[];
extern s32* g_MagicMissileModels[FIN_FRAMES];

void MagicDrawPuff(void);

#endif
