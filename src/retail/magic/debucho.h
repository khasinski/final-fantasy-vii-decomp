#ifndef RETAIL_MAGIC_DEBUCHO_H
#define RETAIL_MAGIC_DEBUCHO_H

#include "effect.h"

// Models, sprites and animation frames
extern ModelRenderDesc g_MagicShadow;
extern ModelRenderDesc g_MagicRing;
extern SpriteRenderDesc g_MagicDust;

// Positions and transforms
extern MATRIX g_MagicShadowMatrix;
extern MATRIX* g_MagicShadowView;
extern MATRIX g_MagicRingMatrix;
extern MATRIX* g_MagicRingView;
extern MATRIX g_MagicScene;
extern SVECTOR g_MagicSceneRotation;

// Drawing buffers and scratchpad pointers
extern TILE g_MagicBackdrop[2];

// Scene state and timing
extern s32 g_MagicBackdropIndex;
extern s16 g_MagicCameraNear[];
extern s16 g_MagicCameraFar[];
extern s32 g_MagicTargets;

#endif
