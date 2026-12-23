#ifndef MAGIC_KAMA_H
#define MAGIC_KAMA_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR turn; // of the attack: where the target is
    s16 pad14;
    s16 phase;
    s16 phaseStep; // of a star: its picture
    s16 radius;
    s16 target;
    s16 pad1E;
} MagicSickleEffect;

extern MagicSickleEffect g_BattleEffectSlots[];
extern u8 g_BattleHitActor;

void MagicDrawPuff(void);
void MagicDrawSickle(void);
void MagicDrawSequence(void);
void BattleSpawnFloatingIconAtPart(s32 actor, s32 icon, s32 scale);
void MagicDrawPuff(void);
void MagicDrawSickle(void);
void MagicDrawSequence(void);

#endif
