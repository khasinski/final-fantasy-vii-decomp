#ifndef RETAIL_MAGIC_BOLT_H
#define RETAIL_MAGIC_BOLT_H

#include "effect.h"

// A thunderbolt, and what it leaves on the ground.
typedef struct {
    s16 startFrame;
    s16 frame; // the sparks count in 1/256
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR rotation;
    s16 depthBias;
    s16 pad1A[3];
} MagicBoltEffect;

void BattleSpawnSparkleEffect(SVECTOR* pos, s16 scaleX, s16 scaleY);

// A piece of rock that jumps up and bounces.
typedef struct {
    s16 bounces; // EFFECT_DONE at the end
    s16 frame;   // since it hit the ground
    SVECTOR pos;
    SVECTOR velocity;
    u8 angle[4]; // 256 to a turn
    s8 spin[4];
    s16 scale;
    s16 pad1E;
} MagicRockEffect;

extern MagicBoltEffect g_BattleEffectSlots[]; // holds rocks too

void MagicDrawBolt(void);
void MagicDrawRock(void);
void MagicDrawBoltSpark(void);
void MagicDrawBoltRing(void);
void MagicDrawBoltGround(void);
void MagicUpdateBolt(void);
void MagicAttachTarget(s32 target, s32 caster);

#endif
