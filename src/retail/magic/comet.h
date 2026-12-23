#ifndef MAGIC_COMET_H
#define MAGIC_COMET_H

#include "effect.h"

// Frames from the sky to the ground
#ifndef COMET_FRAMES
#define COMET_FRAMES 15
#endif

// The slot of every part of comet and cometeo.
typedef struct {
    s16 state; // of the falling comet: the target; of a rock: how often it bounced; of the shower: the next target
    s16 frame; // of a rock: since the second bounce
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation; // 256 to the turn
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicCometEffect;

extern MagicCometEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;

void MagicDrawComet(void);
void MagicDrawCrater(void);
void MagicDrawRock(void);
void MagicDrawBurst(void);

#endif
