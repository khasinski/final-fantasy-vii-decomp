#ifndef RETAIL_MAGIC_FLARE_SPELL_H
#define RETAIL_MAGIC_FLARE_SPELL_H

#include "effect.h"

// Flare (flea) and Super Flare (sflea).
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 frameIndex; // or the number of sparks sent out so far
    s16 angle;
    s16 phase; // of the rays: added to the angle
    s16 spin;  // or how far the lens flare is pulled towards the camera
    s16 size; // or the radius of the target
    s16 growth;
    s16 pad18[4];
} MagicFlareEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 depthBias; // negative: towards the camera
    s16 size;
    s16 outward;
    s16 pad1A[3];
} MagicFlareSpark;

#define FLARE_MODEL ((ModelRenderDesc*)0x1F800000)
#define FLARE_SPARK_COUNT 18
#define FLARE_BURST_COUNT 44
#define FLARE_SPARK_DISTANCE 0x1450

extern MagicFlareEffect g_BattleEffectSlots[];

void MagicDrawFlareRays(void);
void MagicDrawFlareShell(void);
void MagicDrawFlareOuterShell(void);
void MagicDrawFlareLens(void);
void MagicDrawFlareRing(void);
void MagicDrawFlareDisc(void);
void MagicDrawFlareGlint(void);
void MagicDrawFlareSpark(void);
void MagicSelectPage(void);

#endif
