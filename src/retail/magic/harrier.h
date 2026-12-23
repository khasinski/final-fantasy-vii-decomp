#ifndef RETAIL_MAGIC_HARRIER_H
#define RETAIL_MAGIC_HARRIER_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SHOT_FRAMES 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14[3];
    s16 kind;
    s16 target;
    s16 pad1E;
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern MATRIX g_MagicShotBasis; // towards the target

void MagicDrawMuzzle(void);
void MagicDrawBurst(void);
void MagicDrawShot(void);
void MagicUpdateShots(void);

#endif
