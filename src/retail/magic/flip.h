#ifndef MAGIC_FLIP_H
#define MAGIC_FLIP_H

#include "effect.h"

// The effect slot holds the page index independently of the display buffer.
typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];

#endif
