#ifndef MAGIC_FROG_H
#define MAGIC_FROG_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 height; // of a tongue: its length in the scale of the model
    s16 pad16;
    s16 distance;
    s16 kind;
    s16 target;
    s16 pad1E;
} MagicFrogEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    SpriteAnim* list[2]; // rising, fading
} MagicSmokeFrames;

extern MagicFrogEffect g_BattleEffectSlots[];
extern MATRIX g_MagicHeading;

void MagicUpdatePath(void);

#endif
