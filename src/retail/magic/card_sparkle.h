#ifndef MAGIC_CARD_SPARKLE_H
#define MAGIC_CARD_SPARKLE_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad0C;
    u8 row; // of the texture, one shape on each
    s16 clut;
    s16 scale;
    s16 target; // of the attack, like the next
    s16 part;
    s16 tpage;
    s16 pad18[4];
} MagicSparkleEffect;

extern MagicSparkleEffect g_BattleEffectSlots[];

void MagicUpdateSparkles(void);

#endif
