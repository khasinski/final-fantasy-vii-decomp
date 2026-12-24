#ifndef RETAIL_MAGIC_QUASAR_H
#define RETAIL_MAGIC_QUASAR_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a bolt: its rotation
    s16 step;         // of a bolt: position in its order of pictures
    s16 kind;         // of a bolt: 1 is the thin one; of a rock: its model
    s16 scale;
    s16 pad1A[3];
} MagicQuasarEffect;

extern MagicQuasarEffect g_BattleEffectSlots[];
extern MATRIX g_MagicDirection;
extern s16 g_MagicDistance;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void MagicDrawBolt(void);
void MagicDrawStorm(void);
void MagicDrawDust(void);
void MagicDrawRock(void);

#endif
