#ifndef RETAIL_MAGIC_ALEX_BEAM_H
#define RETAIL_MAGIC_ALEX_BEAM_H

#include "alex.h"

// The second half of the effect: the beams of Alexander, the blast and the sequence itself.
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define ALEX_MODEL 3
#define ALEX_TARGET_Z 5000 // the middle of the targets in the scene

typedef struct {
    s16 state; // EFFECT_DONE ends the effect
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    union {
        s32 all;
        u8 axis[4]; // in 1/256 of a turn
    } spin;
    s16 scale;
    s16 rise;
    s16 colorTo; // place in the colours of the beam
    s16 colorFrom;
} AlexEffect;

extern AlexEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;

#endif
