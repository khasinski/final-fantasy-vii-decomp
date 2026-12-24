#ifndef RETAIL_MAGIC_YU_WAKU_H
#define RETAIL_MAGIC_YU_WAKU_H

#include "effect.h"
#include "launch.h"

#define KIND_COUNT 4 // of bubbles and drops

extern SpriteAnim* g_MagicBubbleFrames[KIND_COUNT];
extern SpriteAnim* g_MagicDropFrames[KIND_COUNT];

void MagicFlipPageAndFade(void);

#endif
