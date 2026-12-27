#ifndef RETAIL_MAGIC_DAISENP_H
#define RETAIL_MAGIC_DAISENP_H

#include "effect.h"

// Scene state and timing
extern s32 g_MagicWandering;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDust;

// Positions and transforms
extern SVECTOR g_MagicWindPos;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicPathSide;
extern VECTOR g_MagicPathStep;
extern VECTOR g_MagicPathDirection;

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicPuff;
extern SpriteRenderDesc g_MagicDustSprite;

#endif
