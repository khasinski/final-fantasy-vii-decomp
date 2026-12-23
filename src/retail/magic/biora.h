#ifndef RETAIL_MAGIC_BIORA_H
#define RETAIL_MAGIC_BIORA_H

#include "effect.h"

typedef struct {
    s16 startFrame; // of a blob: which of the models it is
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 pad14[6];
} MagicBioraEffect;

extern MagicBioraEffect g_BattleEffectSlots[];

#endif
