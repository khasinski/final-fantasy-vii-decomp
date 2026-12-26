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

#endif
