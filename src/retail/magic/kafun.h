#ifndef RETAIL_MAGIC_KAFUN_H
#define RETAIL_MAGIC_KAFUN_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicPollenEffect;

// One grain of pollen; its place follows from these and the slot of the cloud.
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicPollen;

extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollen g_MagicPollen[200];

MagicPollen* MagicAddPollen(void);
void MagicDrawMist(void);
void MagicDrawPollen(MagicPollenEffect* effect);

#endif
