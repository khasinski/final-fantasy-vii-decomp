#ifndef MAGIC_ENERGY_H
#define MAGIC_ENERGY_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the controller keeps the position of the target here
    s16 angle;
    s16 shape;
    s16 length;
    s16 unused1A; // set, but nothing reads it
    s16 target;
    s16 pad1E;
} MagicEnergyEffect;

extern MagicEnergyEffect g_BattleEffectSlots[];
extern MagicEnergyEffect g_BattleDetachedSlots[];
extern MATRIX g_MagicBeamBasis;

void MagicDrawBattleImpact(void);
void MagicDrawBlast(void);
void MagicDrawDebris(void);
void MagicDrawWhirl(void);
void MagicDrawFlash(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicUpdateEnergy(void);
void MagicRandomOffset(s32 base, s32 range, SVECTOR* out);

#endif
