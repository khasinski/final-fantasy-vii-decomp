#ifndef MAGIC_KIEN_H
#define MAGIC_KIEN_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the slash: its rotation
    s16 target;
    s16 caster;
    s16 animation; // of a spark
    s16 heading;
    s16 pad1C[2];
} MagicBladeEffect;

extern MagicBladeEffect g_BattleEffectSlots[];

void MagicUpdateBlade(void);
void MagicDrawSlash(void);
s32 MagicDrawBlade(void);

#endif
