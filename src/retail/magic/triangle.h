#ifndef MAGIC_TRIANGLE_H
#define MAGIC_TRIANGLE_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the angles, or the target's place
    s16 type;
    s16 angle;
    s16 scale;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicTriangleEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define SMOKE_PLAIN 4
#define FLIGHT_FRAMES 5
#define TRIANGLE_FRAMES 40
#define FLASH_FRAMES 20
#define UPDATE_FRAMES 80

extern MagicTriangleEffect g_BattleEffectSlots[];
extern MagicTriangleEffect g_BattleDetachedSlots[];

void MagicDrawSmoke(void);

#endif
