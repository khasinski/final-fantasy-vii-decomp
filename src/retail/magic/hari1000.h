#ifndef RETAIL_MAGIC_HARI1000_H
#define RETAIL_MAGIC_HARI1000_H

#include "effect.h"

// Scene state and timing
extern s32 g_MagicPuffFrameCount;   // of its animation
extern s32 g_MagicDebrisFrameCount; // of its animation
extern u_long g_MagicNeedleTexture[];
extern u_long g_MagicDebrisTexture[];
extern u_long g_MagicPuffTexture[];

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicPuff;
extern SpriteRenderDesc g_MagicDebris;
extern s32 g_MagicNeedleModel[];

// Positions and transforms
extern SVECTOR g_MagicTurn;
extern VECTOR g_MagicNeedleScale;

#endif
