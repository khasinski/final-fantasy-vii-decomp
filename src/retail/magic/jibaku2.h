#ifndef MAGIC_JIBAKU2_H
#define MAGIC_JIBAKU2_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: the place of the caster
    s16 elevation; // of a ray
    s16 kind;      // of a burst: its picture; of a ray: its heading; of debris: its sprite
    s16 pad18[2];
    s16 target;
    s16 caster;
} MagicBlastEffect;

// Kinds of bursts. The first ones come from the caster while it crumbles.
#define BURST_SMALL_KINDS 4
#define BURST_BURN_LARGE 4
#define BURST_FLYING 5 // flies away
#define BURST_BURN_SMALL 6
#define BURST_KINDS 7

extern MagicBlastEffect g_BattleEffectSlots[];
extern MagicBlastEffect g_BattleDetachedSlots[];

void MagicDrawBurst(void);
void MagicUpdateDarkness(void);
void MagicDrawSpike(void);
void MagicDrawDust(void);

#endif
