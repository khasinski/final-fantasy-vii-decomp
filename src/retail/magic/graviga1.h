#ifndef MAGIC_GRAVIGA1_H
#define MAGIC_GRAVIGA1_H

#include "effect.h"

// Demi 2: a light flies to the target, where halos flicker, sparks circle and streaks of light close in.
typedef struct {
    s16 startFrame; // of a halo or a circle: also how far ahead of the others it is
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR velocity; // or the rotation
    s16 depth;        // of a circle: its radius
    s16 size;
    u8 pad[4];
} MagicGravityEffect;

// A streak of light. It grows from the start to the end, then the start catches up.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR start;
    SVECTOR end;
    SVECTOR startSide; // how wide it is
    SVECTOR endSide;
} MagicStreak;

#define STREAK_COUNT 20

extern MagicGravityEffect g_BattleEffectSlots[];
extern MagicStreak g_MagicStreaks[STREAK_COUNT];

void MagicDrawStreak(MagicStreak* streak);

#endif
