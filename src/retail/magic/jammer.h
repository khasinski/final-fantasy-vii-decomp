#ifndef RETAIL_MAGIC_JAMMER_H
#define RETAIL_MAGIC_JAMMER_H

#include "effect.h"
#include "hit_draw.h"

// Coloured rings fly from the caster to the target, which a pulse and puffs of smoke surround (jammer, jammer2) or
// glints and bursts (daionpa).
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target (or targets' centre) is
    s16 kind; // of a ring or a puff: its picture
    s16 yaw; // of a ring: towards the target; nothing reads it
    s16 scale; // of a puff: set, but nothing reads it
    s16 pad1A;
    s16 target;
    s16 caster; // nothing reads it
} MagicJammerEffect;

extern MagicJammerEffect g_BattleEffectSlots[];

#define RING_FRAMES 20
#define RING_FLIGHT 15 // frames to the target
#define RING_SPAWN_FRAMES 20
#define RING_KINDS 7
#define PUFF_KINDS 3
#define PUFF_SPREAD 600

void MagicDrawPuff(void);
void MagicDrawScreenWave(void);
void MagicDrawRing(void);
void MagicUpdateAttack(void);

#endif
