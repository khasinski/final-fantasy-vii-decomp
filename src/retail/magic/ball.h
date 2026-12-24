#ifndef MAGIC_BALL_H
#define MAGIC_BALL_H

#include "effect.h"

// A ball that flies from the caster to the target and what it turns into there.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR velocity; // or the rotation of a ring
    s16 depthBias;
    s16 pad1A[3];
} MagicBallEffect;

extern MagicBallEffect g_BattleEffectSlots[];

void MagicDrawBall(void);
void MagicUpdateBall(void);
void MagicDrawBallGlow(void);
void MagicDrawBallRing(void);
void MagicDrawBallSparks(void);
void MagicDrawCharge(void);
void MagicUpdateHit(void);
void MagicUpdateCharge(void);
void MagicAttachTarget(s32 target, s32 caster);

#endif
