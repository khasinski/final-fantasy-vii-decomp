#ifndef RETAIL_MAGIC_SMOKE_H
#define RETAIL_MAGIC_SMOKE_H

#include "effect.h"

// Smoke around a target (minimam, todo) or around the middle of all targets (kusai, ayasii). Of the attack: the box the
// puffs come up in. Each frame takes a few puffs of the pool, and a task of their own draws them.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 width;
    s16 rise; // of the box over the place; in todo its height
    s16 height;
    s16 scale;
    s16 pad16;
    union {
        s16 firstPuff; // of the puffs of a frame: the first in the pool
        s16 target;    // of the attack in minimam and todo
    } u;
    s16 pad1A[3];
} MagicSmokeEffect;

extern MagicSmokeEffect g_BattleEffectSlots[];
extern MagicSmokeEffect* g_MagicPageTask;
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicNextPuff;

#endif
