#ifndef MAGIC_FIREBALL_H
#define MAGIC_FIREBALL_H

#include "effect.h"

#define FLIGHT_FRAMES 8

// The fireball, its explosions and debris, or the controller.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the controller keeps the position of the target here
    s16 pad14;
    s16 shape;
    s16 pad18[2];
    s16 target;
    s16 pad1E;
} MagicFireballEffect;

extern MagicFireballEffect g_BattleEffectSlots[];
extern MagicFireballEffect g_BattleDetachedSlots[];

void MagicDrawExplosion(void);
void MagicDrawFireball(void);
void MagicDrawDebris(void);
void MagicUpdatePath(void);
void MagicRandomOffset(s32 base, s32 range, SVECTOR* out);

#endif
