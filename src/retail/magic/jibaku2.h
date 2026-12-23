#ifndef MAGIC_JIBAKU2_H
#define MAGIC_JIBAKU2_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: the place of the caster
    s16 elevation; // of a ray
    s16 kind;      // of a burst: its picture; of a ray: its heading
    s16 pad18[2];
    s16 target;
    s16 caster;
} MagicBlastEffect;

#define BURST_FLYING 5 // the kind of burst that flies away

extern MagicBlastEffect g_BattleEffectSlots[];
extern MagicBlastEffect g_BattleDetachedSlots[];

void MagicDrawBurst(void);
void MagicDrawDarkness(void);
void MagicDrawSpike(void);
void MagicDrawDust(void);

#endif
