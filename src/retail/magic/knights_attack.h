#ifndef RETAIL_MAGIC_KNIGHTS_ATTACK_H
#define RETAIL_MAGIC_KNIGHTS_ATTACK_H

#include "knights.h"

// The attacks of the single knights: each flies in, strikes and fades out again.

#define HAND_BONE 30 // of the third and the ninth knight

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

void MagicStepRamp(void);
void MagicSpawnImpactFromBone(KnightModel* knight);
void MagicSpawnSlashRing(KnightRingDesc* desc, SVECTOR* pos);
void MagicDrawArthurFlash(void);
void MagicTriggerSlashRingA(void);
void MagicDrawSparkle(void);
void MagicDrawSpinRing(void);
void MagicDrawStarCircle(void);

// Puts the knight on a circle in the plane given by orbit; scaleY makes an ellipse of it. The work is read again after
// every call.
#define PLACE_ON_ORBIT(knight, orbit, work, angle, radius, scaleY, z)                                                  \
    RotMatrixYXZ((orbit), &(work)->mat);                                                                               \
    (work)->v.vx = (rcos(angle) * (radius)) >> 12;                                                                     \
    (work)->v.vy = (rsin(angle) * (radius)) >> 12;                                                                     \
    (work)->v.vz = 0;                                                                                                  \
    (work)->scale.vx = (work)->scale.vz = 0x1000;                                                                      \
    (work)->scale.vy = (scaleY);                                                                                       \
    ScaleMatrix(&(work)->mat, &(work)->scale);                                                                         \
    ApplyMatrixSV(&(work)->mat, &(work)->v, &(work)->v);                                                               \
    (knight)->pos.vx = (work)->v.vx;                                                                                   \
    (knight)->pos.vy = (work)->v.vy;                                                                                   \
    (knight)->pos.vz = (work)->v.vz + (z)

#endif
