#ifndef MAGIC_GAISEI_H
#define MAGIC_GAISEI_H

#include "effect.h"

extern VECTOR g_MagicPagePos;

void MagicCopyGround(RECT* source, RECT* area);

// The two kinds of puff: a flame and smoke
extern SpriteAnim g_GaiseiFlameAnim;
extern SpriteAnim g_GaiseiSmokeAnim;
#ifdef RETAIL_JP
extern SpriteAnimPair g_MagicSmokeAnims;
#else
extern SpriteAnim* g_MagicSmokeAnims[2];
#endif

// Scene state and timing
extern s16 g_MagicTargets;
extern s16 g_MagicNearestVertices[NUM_BATTLE_ACTOR];
extern s16 g_MagicFlashLevel;
extern u16 g_MagicPicturePixels[2];

// Positions and transforms
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicRestPositions[NUM_BATTLE_ACTOR];
extern SVECTOR g_MagicBlastAngles;
extern SVECTOR g_MagicGlowAngles;
extern VECTOR g_MagicGroundScale;
extern SVECTOR g_MagicGroundAngles;
extern SVECTOR g_MagicGroundVertices[];
extern SVECTOR g_MagicGroundFrom[];
extern SVECTOR g_MagicGroundTo[];

// Models, sprites and animation frames
extern s32 g_MagicGroundModel[]; // its shape moves from g_MagicGroundFrom to g_MagicGroundTo
extern SpriteRenderDesc g_MagicSmoke;
extern ModelRenderDesc g_MagicBlast;
extern ModelRenderDesc g_MagicGlow;
extern ModelRenderDesc g_MagicGround;

// Drawing buffers and scratchpad pointers
extern RECT g_MagicPageArea;
extern RECT g_MagicPageSource;
extern RECT g_MagicPicture;

#endif
