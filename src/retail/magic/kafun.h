#ifndef RETAIL_MAGIC_KAFUN_H
#define RETAIL_MAGIC_KAFUN_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the cone: its rotation
    s16 angle;        // of the pollen: towards the target; of the mist: how far it drifts in a frame
    s16 level;        // of the mist: its brightness
    s16 scale;
    s16 spread;       // of the pollen and the cone: how much wider they have become, in 1/256
    s16 target;
    s16 pad1E;
} MagicPollenEffect;

// One grain of pollen; its place follows from these and the slot of the cloud.
typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicPollen;

#define POLLEN_COUNT 200
#define POLLEN_FRAMES 25 // the life of a grain
#define FLIGHT_FRAMES 20 // to the target

// The mist and the cone appear and vanish together.
#define CLOUD_FADE_IN 8
#define CLOUD_FADE_OUT 38
#define CLOUD_FRAMES 45

extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollen g_MagicPollen[POLLEN_COUNT];

MagicPollen* MagicAddPollen(void);
void MagicDrawMist(void);
void MagicDrawPollen(MagicPollenEffect* effect);

#endif
