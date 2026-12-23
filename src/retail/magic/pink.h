#ifndef RETAIL_MAGIC_PINK_H
#define RETAIL_MAGIC_PINK_H

#include "spark_beam.h"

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

extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;

s16 MagicAddDrop(void);
void MagicDrawDrop(void);
void MagicDrawRing(void);

#endif
