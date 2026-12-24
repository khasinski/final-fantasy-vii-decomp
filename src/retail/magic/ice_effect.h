#ifndef RETAIL_MAGIC_ICE_EFFECT_H
#define RETAIL_MAGIC_ICE_EFFECT_H

#include <common.h>
#include <libgte.h>

// One layout for the tasks of brizag and brizag2, except the plumes and the arcs.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angles[2];
    s16 scale;
    s16 growth;
    s16 offset;   // from a spike to its target; of the rock that falls: its height, above the ground negative
    s16 speed;    // at which a spike comes closer or the rock falls
    s16 duration; // of a spike; of the spike spawner in brizag: not 0 when the ice bursts instead of rising
    s16 step;     // round of spikes; of the dust or the rising plumes: its first puff
    s16 pad1C[2];
} MagicIceEffect;

#define STAGE_FADE_FRAMES 10 // of the light on the ground

#endif
