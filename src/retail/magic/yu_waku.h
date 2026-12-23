#ifndef RETAIL_MAGIC_YU_WAKU_H
#define RETAIL_MAGIC_YU_WAKU_H

#include "effect.h"

#define KIND_COUNT 4 // of bubbles and drops

extern u_long g_MagicTexture[];
extern SpriteAnim* g_MagicBubbleFrames[KIND_COUNT];
extern SpriteAnim* g_MagicDropFrames[KIND_COUNT];

void MagicSpawnPath(s32 target, s32 caster);
void MagicFlipPageAndFade(void);

#endif
