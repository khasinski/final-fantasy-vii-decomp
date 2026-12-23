#ifndef RETAIL_MAGIC_KNIGHTS_ATTACK_H
#define RETAIL_MAGIC_KNIGHTS_ATTACK_H

#include "knights.h"

// The attacks of the single knights: each flies in, strikes and fades out again.

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define LERP(from, to, t) ((from) + ((((to) - (from)) * (t)) >> 12))

// The trail behind a blade: a strip between two points of the impact bone.
typedef struct {
    SVECTOR tip;
    SVECTOR hilt;
    CVECTOR color;
} KnightTrail;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    KnightSkeleton* skel;
    s16 pad18[4];
} KnightEffect;

typedef struct {
    SVECTOR v;
    MATRIX mat;
} KnightTurnWork;

typedef struct {
    SVECTOR v;
    VECTOR scale;
    MATRIX mat;
} KnightOrbitWork;

extern KnightEffect g_BattleEffectSlots[];

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicSpawnKnightModel(KnightSkeleton* skel, s32 frames, KnightTrail* trail);
void MagicDrawKnight(KnightSkeleton* skel);
void MagicStepKnightSkeleton(KnightSkeleton* skel);
void MagicQueueKnightDamage(void);
void MagicStepRamp(void);
void MagicSpawnImpactFromBone(KnightSkeleton* skel);
void MagicSpawnSlashRing(KnightRingDesc* desc, SVECTOR* pos);

#endif
