#ifndef MAGIC_CHO_KYU_H
#define MAGIC_CHO_KYU_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[10];
} MagicFlashEffect;

extern MATRIX g_MagicBurstBasis;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

#endif
