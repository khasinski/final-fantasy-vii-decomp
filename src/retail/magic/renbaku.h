#ifndef RETAIL_MAGIC_RENBAKU_H
#define RETAIL_MAGIC_RENBAKU_H

#include "effect.h"

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicPuff;

// Scene state and timing
extern s32 g_MagicTargets;
extern s32 g_MagicNextPuff;

// Positions and transforms
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicFromCamera;
extern VECTOR g_MagicSideways;
extern VECTOR g_MagicPathStep;

#endif
