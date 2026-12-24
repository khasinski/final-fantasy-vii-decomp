#ifndef RETAIL_MAGIC_SUNA_H
#define RETAIL_MAGIC_SUNA_H

#include "beam_spark.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the targets are, of the cone: its rotation
    s16 angle;
    s16 kind;
    s16 scale;
    s16 width; // of the cone and of the pollen, on top of 256
    s16 pad1C[2];
} MagicPollenEffect;

extern MagicPollenEffect g_BattleEffectSlots[];

void MagicUpdatePollen(void);
void MagicDrawCone(void);

#endif
