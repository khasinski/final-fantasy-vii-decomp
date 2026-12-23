#ifndef MAGIC_COMETEO_H
#define MAGIC_COMETEO_H

#include "effect.h"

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
extern s32 g_MagicCaster;
extern SVECTOR g_MagicCenter;

#endif
