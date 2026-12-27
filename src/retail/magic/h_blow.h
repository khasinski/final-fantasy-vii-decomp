#ifndef RETAIL_MAGIC_H_BLOW_H
#define RETAIL_MAGIC_H_BLOW_H

#include "effect.h"

extern SpriteAnim g_MagicFlameFrames;

// Scene state and timing
extern s32 g_MagicTarget;
extern u8 g_MagicTargetFlags;

// Positions and transforms
extern SVECTOR g_MagicTargetRoot;
extern MATRIX g_MagicView;
extern MATRIX g_MagicShadowMatrix;
extern MATRIX g_MagicMatrix;
extern SVECTOR* g_MagicCasterPos;

// Models, sprites and animation frames
extern ModelRenderDesc g_MagicBurst;
extern ModelRenderDesc g_MagicRing;
extern SpriteRenderDesc g_MagicFlame;
extern ModelRenderDesc g_MagicShadow;

// Drawing buffers and scratchpad pointers
extern ScaleWork* g_MagicBurstWork;
extern ScaleWork* g_MagicRingWork;
extern ModelWork* g_MagicFlameWork;
extern VectorWork* g_MagicThrownWork;

#endif
