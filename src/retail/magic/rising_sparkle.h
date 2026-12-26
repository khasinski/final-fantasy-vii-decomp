#ifndef RETAIL_MAGIC_RISING_SPARKLE_H
#define RETAIL_MAGIC_RISING_SPARKLE_H

#include "effect.h"

#define STEP_WORK ((VectorWork*)0x1F800000)
#define SPARKLE_FADE_FRAME 13
#define SPARKLE_FADE_FRAMES 4

// Rings of sparkles that fly outwards and turn upwards as they slow down (almighty, esna, resist, w_wind).
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    SVECTOR rotation; // the way it flies
    s16 speed;        // in sixteenths
    s16 scale;
    s16 spin; // added to rotation.vx in each frame
    s16 pad1E;
} MagicSparkleEffect;

extern MagicSparkleEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicDirection; // the rotation of the next sparkle
extern s32 g_MagicSparkleCount;  // in a ring
extern s32 g_MagicTargetCount;
extern s32 g_MagicTargets;

void MagicDrawSparkle(void);
void MagicUpdateSparkles(void);
void MagicSpawnSparkles(s32 target, s32 caster);

#endif
