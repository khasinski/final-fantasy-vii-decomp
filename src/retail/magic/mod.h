#ifndef MAGIC_MOD_H
#define MAGIC_MOD_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // or the target
    s16 angle;
    s16 type;
    s16 radius;
    s16 step; // or the frame of arrival
    s16 target;
    s16 caster;
} MagicSerpentEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define TRAIL_LENGTH 16
#define SEGMENT_COUNT 14
#define FULL_LEVEL 16
#define SHADOW_FRAMES 60
#define PUFF_FRAMES 30
#define RING_COUNT 32

extern MagicSerpentEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTrail[TRAIL_LENGTH];

void MagicDrawPuff(void);
void MagicUpdateAttack(void);
void MagicDrawSerpent(void);
void MagicDrawShadow(void);
void MagicDrawRing(void);
void MagicUpdatePuffs(void);

#endif
