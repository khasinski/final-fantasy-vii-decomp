#ifndef RETAIL_MAGIC_TOYBOX_H
#define RETAIL_MAGIC_TOYBOX_H

#include "effect.h"

// Models, sprites and animation frames
extern s32 g_MagicHammerModel[];
extern s32 g_MagicToyModel1[];
extern s32 g_MagicToyModel2[];
extern s32 g_MagicToyModel3[];
extern BattleSpriteDesc g_MagicBurst;
extern SpriteRenderDesc g_MagicDust;
extern s32* g_MagicToyModel;

// Scene state and timing
extern s32 g_MagicTargets;

// Positions and transforms
extern SVECTOR g_MagicCasterPos;

#endif
