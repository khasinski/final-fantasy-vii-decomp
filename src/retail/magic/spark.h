#ifndef MAGIC_SPARK_H
#define MAGIC_SPARK_H

#include "effect.h"
#include "attack_target.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad: speed
    SVECTOR velocity; // of a thread: its direction, of an arc, vx: its yaw
    s32 pad14;
    s16 size;
    s16 growth; // of arcs and bursts: the grey; of the effect: half the height of the target, "size" is half the width
    s16 step;
    s16 pad1E;
} MagicSparkEffect;

// How a target shakes.
typedef struct {
    s16 phase;
    s16 pad2[2];
    s16 count;
} MagicShake;

extern MagicSparkEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCasterPos; // pad: its radius

void MagicDrawFlash(void);
void MagicDrawGlow(void);
void MagicDrawThread(void);
void MagicDrawBeam(void);

#endif
