#ifndef MAGIC_ENERGY_H
#define MAGIC_ENERGY_H

#include "effect.h"
#include "targets.h"
#include "hit_draw.h"

// One layout for the tasks of energy, hado and ho_den.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of a spark: its rotation
    s16 angle; // of the debris
    s16 picture; // of the debris and the sparks
    s16 length;
    s16 unused1A; // set, but nothing reads it
    s16 target;
    s16 pad1E;
} MagicEnergyEffect;

extern MagicEnergyEffect g_BattleEffectSlots[];
extern MagicEnergyEffect g_BattleDetachedSlots[];
extern MATRIX g_MagicBeamBasis;

void MagicDrawWhirl(void);
void MagicDrawFlash(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicUpdateEnergy(void);

#endif
