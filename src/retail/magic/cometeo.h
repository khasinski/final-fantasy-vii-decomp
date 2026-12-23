#ifndef MAGIC_COMETEO_H
#define MAGIC_COMETEO_H

#define COMET_FRAMES 10
#include "comet.h"

typedef struct {
    s16 startFrame; // in the controller: the next entry of the hit list
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation;
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicCometEffect;

extern MagicCometEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCenter;

#endif
