#ifndef MAGIC_AEROGA_H
#define MAGIC_AEROGA_H

#include "effect.h"

#define STRIP_COUNT 200
#define STRIP_COLORS 7
#define STRIP_LIFETIME 16
#define SPIRAL_COUNT 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR target;
    s16 angle;
    s16 radius;
    s16 growth;
    s16 pad1A;
    s16 targetIndex;
    s16 pad1E;
} MagicWindEffect;

// One piece of a spiral: a ribbon between two points.
typedef struct {
    s16 active;
    s16 frame;
    SVECTOR head; // the newer end
    SVECTOR tail;
} MagicStrip;

typedef struct {
    s16 r;
    s16 g;
    s16 b;
} MagicStripColor;

extern MagicWindEffect g_BattleEffectSlots[];
extern s16 g_MagicBrightness;
extern s16 g_MagicFinished;
extern MagicStrip g_MagicStrips[STRIP_COUNT];
extern MagicStripColor g_MagicStripColors[STRIP_COLORS];
extern s16 g_MagicSpiralHeights[SPIRAL_COUNT + 1]; // the last one is not used

void MagicDrawStrips(void);
void MagicUpdateSpiral(void);
void MagicUpdateWind(void);

#endif
