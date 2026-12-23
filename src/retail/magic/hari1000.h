#ifndef RETAIL_MAGIC_HARI1000_H
#define RETAIL_MAGIC_HARI1000_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 depth;
    s16 yaw;     // of a needle
    s16 angle;   // or the pitch of a needle
    s16 picture; // or the target of the attack
    s16 pad1E;
} MagicNeedleEffect;

extern MagicNeedleEffect g_BattleEffectSlots[];

void MagicDrawPuff(void);
void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset);

#endif
