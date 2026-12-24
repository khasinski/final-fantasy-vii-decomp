#ifndef MAGIC_COMET_H
#define MAGIC_COMET_H

#include "effect.h"
#include "attack_target.h"

// Frames from the sky to the ground
#ifndef COMET_FRAMES
#define COMET_FRAMES 15
#endif

// One layout for the tasks of comet and cometeo.
typedef struct {
    // Of the controller of comet: the target; of cometeo: the next entry of the hit list. Of a rock: its bounces.
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation; // of a rock, 256 to the turn
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicCometEffect;

extern MagicCometEffect g_BattleEffectSlots[];

void MagicDrawComet(void);
void MagicDrawSpark(void);
void MagicDrawCrater(void);
void MagicDrawRock(void);
void MagicDrawBurst(void);

#endif
