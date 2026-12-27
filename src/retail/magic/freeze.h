#ifndef RETAIL_MAGIC_FREEZE_H
#define RETAIL_MAGIC_FREEZE_H

#include "effect.h"

extern SpriteAnim g_MagicPuffFrames;

// Positions and transforms
extern SVECTOR g_MagicCenter;
extern MATRIX g_MagicIceMatrix;
extern MATRIX g_MagicFlareMatrix;
extern MATRIX g_MagicWaveMatrix;
extern MATRIX g_MagicPillarMatrix;
extern MATRIX g_MagicRingMatrix;

// Scene state and timing
extern s32 g_MagicTarget;

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicFlake;
extern ModelRenderDesc g_MagicIce;
extern ModelRenderDesc g_MagicFlare;
extern SpriteRenderDesc g_MagicPuff;
extern ModelRenderDesc g_MagicWave;
extern ModelRenderDesc g_MagicSpikes;
extern ModelRenderDesc g_MagicRing;

#endif
