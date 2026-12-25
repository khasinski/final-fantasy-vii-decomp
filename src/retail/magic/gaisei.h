#ifndef MAGIC_GAISEI_H
#define MAGIC_GAISEI_H

#include "effect.h"

extern VECTOR g_MagicPagePos;

void MagicCopyGround(RECT* source, RECT* area);

// The two kinds of puff: a flame and smoke
#ifdef RETAIL_JP
extern SpriteAnimPair g_MagicSmokeAnims;
#else
extern SpriteAnim* g_MagicSmokeAnims[2];
#endif

#endif
