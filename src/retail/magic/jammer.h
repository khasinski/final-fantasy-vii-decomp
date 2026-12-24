#ifndef RETAIL_MAGIC_JAMMER_H
#define RETAIL_MAGIC_JAMMER_H

#include "effect.h"
#include "hit_draw.h"

// Chips fly from the caster to the target, which a pulse and puffs of smoke surround (jammer, jammer2, daionpa).
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 kind; // of a chip or a puff: its picture
    s16 yaw; // of a chip: towards the target; nothing reads it
    s16 scale; // of a puff: set, but nothing reads it
    s16 pad1A;
    s16 target;
    s16 caster;
} MagicJammerEffect;

extern MagicJammerEffect g_BattleEffectSlots[];

#define CHIP_FRAMES 20
#define CHIP_FLIGHT 15 // frames to the target
#define CHIP_SPAWN_FRAMES 20
#define CHIP_KINDS 7
#define PUFF_KINDS 3
#define PUFF_SPREAD 600

void MagicDrawPuff(void);
void MagicDrawScreenWave(void);
void MagicDrawChip(void);
void MagicUpdateAttack(void);

#endif
