#ifndef RETAIL_MAGIC_TIFA_TRAIL_H
#define RETAIL_MAGIC_TIFA_TRAIL_H

#include "tifa.h"

// What the updates of the attacks and the effects that they start keep in a slot.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 pad0E[3];
    s16 target;
    s16 pad16;
    s16 palette;
    s16 pad1A[3];
} TifaHitEffect;

// Draws a trail of three lines of points: two edges and the middle. The effect ends when no points are left.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[10];
    s16 trail; // the first of three
    s16 duration;
    s16 pad1C[2];
} TifaTrailEffect;

typedef union {
    TifaHitEffect hit;
    TifaTrailEffect trail;
} TifaEffect;

extern TifaEffect g_BattleEffectSlots[];

void MagicDrawHitBurstA(void);
void BattleSpawnPartFlickerEffect(s32 actor);

// Takes the next trail and empties it.
static inline void MagicNewTrail(s32 length) {
    s32 trail = g_MagicNextTrail;

    g_MagicTrails[trail].write = g_MagicTrails[trail].read = g_MagicTrails[trail].count = 0;
    g_MagicTrails[trail].length = length;
    if (++g_MagicNextTrail >= TRAIL_COUNT) {
        g_MagicNextTrail = 0;
    }
}

#endif
