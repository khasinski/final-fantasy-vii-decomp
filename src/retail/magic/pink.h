#ifndef RETAIL_MAGIC_PINK_H
#define RETAIL_MAGIC_PINK_H

#include "beam_spark.h"

#define DROP_COUNT 150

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
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;

s16 MagicAddDrop(void);
void MagicDrawDrop(void);
void MagicDrawRing(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

#endif
