#ifndef MAGIC_SAIKYO_H
#define MAGIC_SAIKYO_H

#include "effect.h"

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
extern s32 g_MagicWaveModel[];
extern s32 g_MagicWaveGroundModel[];

void MagicDrawChip(void);
void MagicDrawFlare(void);
void MagicDrawBlast(void);
void MagicDrawWave(void);

#endif
