#ifndef RETAIL_MAGIC_BEAT_H
#define RETAIL_MAGIC_BEAT_H

#include "effect.h"

// A ring of light settles over the target, sparks rain down, then dust bursts out from under it.
typedef struct {
    s16 startFrame; // of what is only updated: the target
    s16 frame;
    SVECTOR pos;
    s16 velocityX;
    s16 angle; // of what flies: the velocity along y
    s16 roll;  // of what flies: the velocity along z
    s16 pad12;
    s16 size;
    s16 depth;
    s16 pad18[4];
} MagicLightEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicLightEffect g_BattleEffectSlots[];

void MagicUpdateSounds(void);
void MagicSpawnLight(s32 target, s32 caster);

#endif
