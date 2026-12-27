#ifndef RETAIL_MAGIC_HIWIND_H
#define RETAIL_MAGIC_HIWIND_H

#include "effect.h"

// Positions and transforms
extern SVECTOR g_MagicTargetPos;
extern VECTOR g_MagicFlameScale;
extern VECTOR g_MagicBombScale;
extern SVECTOR g_MagicBombAngles;
extern SVECTOR g_MagicBlastAngles;
extern VECTOR g_MagicBlastScale;

// Scene state and timing
extern s16 g_MagicTargets;
extern s16 g_MagicFlashLevel;
extern s32 g_MagicFlameFrameCount;
extern s32 g_MagicSmokeFrameCount;
extern s16 g_MagicHits;

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicFlame;
extern SpriteRenderDesc g_MagicSmoke;
extern ModelRenderDesc g_MagicBomb;
extern ModelRenderDesc g_MagicBlast;

#endif
