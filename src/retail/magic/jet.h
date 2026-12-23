#ifndef MAGIC_JET_H
#define MAGIC_JET_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the whole effect: where the target is
    s16 yaw;
    s16 pad16;
    s16 length;
    s16 picture;
    s16 target;
    s16 pad1E;
} MagicJetEffect;

extern MagicJetEffect g_BattleEffectSlots[];

#endif
