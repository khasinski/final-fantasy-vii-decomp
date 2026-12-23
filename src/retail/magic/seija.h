#ifndef RETAIL_MAGIC_SEIJA_H
#define RETAIL_MAGIC_SEIJA_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 kind;
    s16 pad1C;
    s16 caster;
} MagicSwordEffect;

extern MagicSwordEffect g_BattleEffectSlots[];

void MagicUpdateSword(void);
void MagicDrawSpark(void);
void MagicUpdatePillar(void);

#endif
