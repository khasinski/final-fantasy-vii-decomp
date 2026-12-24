#ifndef RETAIL_MAGIC_WHITE_FANG_H
#define RETAIL_MAGIC_WHITE_FANG_H

#include "effect.h"

// White Fang (hakugek1, hakugek2): the controller, a glint, a shard, a ring or a burst.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the glints keep their rotation here, the effect itself its target
    s16 angle;
    s16 picture;
    s16 width;
    s16 pad1A;
    s16 target;
    s16 caster;
} MagicFangEffect;

extern MagicFangEffect g_BattleEffectSlots[];

void MagicDrawGlint(void);
void MagicDrawShard(void);
void MagicDrawRing(void);
void MagicDrawBurst(void);
void MagicUpdateFang(void);
void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset);

#endif
