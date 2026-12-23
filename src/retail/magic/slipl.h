#ifndef MAGIC_SLIPL_H
#define MAGIC_SLIPL_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SCRATCH_MODEL ((ModelRenderDesc*)0x1F800000)
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 spin;
    s16 angle;
    s16 radius; // of the sparks: half the width of the box they rise in
    s16 radiusStep;
    s16 rise; // of a spark: its scale
    s16 size;
    s16 growth;
    s16 target;
    s16 pad1C[2];
} MagicSleepEffect;

extern MagicSleepEffect g_BattleEffectSlots[];

void MagicDrawMoon(void);
void MagicUpdateSparks(void);
void MagicSpawnMoon(s32 target, s32 caster);

#endif
