#ifndef MAGIC_NAPALM_H
#define MAGIC_NAPALM_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 angle;
    s16 pad16[2];
    s16 type;
    s16 target;
    s16 pad1E;
} MagicNapalmEffect;

#define FLIGHT_FRAMES 10 // of the missile

#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])

extern MagicNapalmEffect g_BattleEffectSlots[];
extern MagicNapalmEffect g_BattleDetachedSlots[];
extern s16 g_MagicWaveModel[]; // of the wave of fire: the size of the vertices, then from [2] on the vertices

void MagicDrawPuff(void);
void MagicDrawDust(void);
void MagicUpdateSpark(void);
void MagicDrawMissile(void);

void MagicDrawWave(void);

#endif
