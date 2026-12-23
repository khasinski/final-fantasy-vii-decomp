#ifndef MAGIC_HO_DEN_H
#define MAGIC_HO_DEN_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of a spark: its rotation
    s16 pad14;
    s16 picture;
    s16 length;
    s16 unused1A; // set, but nothing reads it
    s16 target;
    s16 pad1E;
} MagicBoltEffect;

extern MagicBoltEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBeamBasis;

void MagicDrawFlash(void);
void MagicDrawBall(void);
void MagicDrawBolt(void);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

#endif
