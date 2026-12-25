#ifndef MAGIC_COSMO_H
#define MAGIC_COSMO_H

#include "effect.h"
#include "hit_draw.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a streak
    s16 angle;
    s16 kind; // of a rock: its model
    s16 pad18[3];
    s16 caster; // never read
} MagicCosmoEffect;

#define STREAK_STEPS 10 // of a streak from its start to the middle of the orb

extern MagicCosmoEffect g_BattleEffectSlots[];
extern MagicCosmoEffect g_BattleDetachedSlots[];
extern MATRIX g_MagicBurstBasis;

void MagicDrawFlash(void);
void MagicDrawGlint(void);
void MagicDrawRock(void);
void MagicDrawShockwave(void);
void MagicDrawBeam(void);
void MagicDrawPillar(void);
void MagicDrawStreak(void);
void MagicDrawCharge(void);
void MagicDrawSparks(void);
void MagicDrawRings(void);

#endif
