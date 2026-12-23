#ifndef RETAIL_MAGIC_SUNA_H
#define RETAIL_MAGIC_SUNA_H

#include "effect.h"

#define SPARK_COUNT 200
#define TARGET_COUNT 10
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the targets are
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 pad1C[2];
} MagicPollenEffect;

// A grain of pollen.
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];

void MagicUpdatePollen(void);
void MagicDrawCone(void);

#endif
