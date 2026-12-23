#ifndef MAGIC_SAIKYO_H
#define MAGIC_SAIKYO_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern MagicWaveEffect g_BattleDetachedSlots[];

void MagicDrawChip(void);
void MagicDrawFlash(void);
void MagicDrawBlast(void);
void MagicDrawWave(void);

#endif
