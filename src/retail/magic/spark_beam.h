#ifndef RETAIL_MAGIC_SPARK_BEAM_H
#define RETAIL_MAGIC_SPARK_BEAM_H

#include "effect.h"

#define SPARK_COUNT 200

// A beam to the target and the sparks or grains that whirl around it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the beam: its rotation
    s16 angle;
    s16 kind;
    s16 length;
    s16 growth;
    s16 target;
    s16 pad1E;
} MagicBeamEffect;

// Its place follows from these and the slot of the beam.
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];

MagicSpark* MagicNewSpark(void);
void MagicDrawSparks(MagicBeamEffect* effect);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

#endif
