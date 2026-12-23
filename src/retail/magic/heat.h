#ifndef MAGIC_HEAT_H
#define MAGIC_HEAT_H

#include "effect.h"

// The orb over the caster, what rises from the ground, or the controller.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 shape;
    u8 pad18[8];
} MagicHeatEffect;

extern MagicHeatEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicUpdateFlash(void);
void MagicDrawOrb(void);
void MagicDrawSwirl(void);
void MagicDrawSpark(void);
void MagicDrawWave(void);
void MagicUpdateHeat(void);

#endif
