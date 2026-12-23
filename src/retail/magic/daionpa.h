#ifndef MAGIC_DAIONPA_H
#define MAGIC_DAIONPA_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the targets are
    s16 kind;
    s16 angle;
    s16 scale;
    s16 pad1A[3];
} MagicSonicEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicSonicEffect g_BattleEffectSlots[];

void MagicDrawScreenWave(void);
void MagicDrawChip(void);
void MagicDrawPulse(void);
void MagicDrawPuff(void);

#endif
