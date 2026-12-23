#ifndef MAGIC_COSMO_H
#define MAGIC_COSMO_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 caster;
} MagicCosmoEffect;

extern MagicCosmoEffect g_BattleEffectSlots[];
extern MagicCosmoEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern MATRIX g_MagicBurstBasis;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void RotTransSV(SVECTOR* in, SVECTOR* out, long* flag);

void MagicDrawFlash(void);
void MagicDrawGlint(void);
void MagicDrawRock(void);
void MagicDrawSphere(void);
void MagicDrawBeam(void);
void MagicDrawPillar(void);
void MagicDrawStreak(void);
void MagicDrawCharge(void);
void MagicDrawSparks(void);
void MagicDrawRings(void);
void MagicDrawBurst(void);
void MagicDrawBattleImpact(void);

#endif
