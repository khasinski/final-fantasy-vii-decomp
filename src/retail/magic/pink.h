#ifndef RETAIL_MAGIC_PINK_H
#define RETAIL_MAGIC_PINK_H

#include "effect.h"

#define SPARK_COUNT 200
#define DROP_COUNT 150
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[2];
    s16 pad1C[2];
} MagicDrop;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;

s16 MagicAddDrop(void);
void MagicDrawDrop(void);
void MagicDrawRing(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

#endif
