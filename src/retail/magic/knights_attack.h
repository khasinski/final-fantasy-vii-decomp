#ifndef RETAIL_MAGIC_KNIGHTS_ATTACK_H
#define RETAIL_MAGIC_KNIGHTS_ATTACK_H

#include "knights.h"

// The attacks of the single knights: each flies in, strikes and fades out again.

#define LERP(from, to, t) ((from) + ((((to) - (from)) * (t)) >> 12))

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    KnightModel* knight;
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
void MagicStepRamp(void);
void MagicSpawnImpactFromBone(KnightModel* knight);
void MagicSpawnSlashRing(KnightRingDesc* desc, SVECTOR* pos);

// Puts the knight on a circle in the plane given by orbit; scaleY makes an ellipse of it. The work is read again after
// every call.
#define PLACE_ON_ORBIT(knight, orbit, work, angle, radius, scaleY, z)                                                  \
    RotMatrixYXZ(orbit, &work->mat);                                                                                   \
    work->v.vx = (rcos(angle) * radius) >> 12;                                                                         \
    work->v.vy = (rsin(angle) * radius) >> 12;                                                                         \
    work->v.vz = 0;                                                                                                    \
    work->scale.vx = work->scale.vz = 0x1000;                                                                          \
    work->scale.vy = scaleY;                                                                                           \
    ScaleMatrix(&work->mat, &work->scale);                                                                             \
    ApplyMatrixSV(&work->mat, &work->v, &work->v);                                                                     \
    knight->pos.vx = work->v.vx;                                                                                       \
    knight->pos.vy = work->v.vy;                                                                                       \
    knight->pos.vz = work->v.vz + z

#endif
