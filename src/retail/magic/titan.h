#ifndef MAGIC_TITAN_H
#define MAGIC_TITAN_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 roll;
    u8 angles[3];
    u8 pad1B;
    u8 spin[3];
    u8 pad1F;
} MagicSpriteEffect;

typedef struct {
    s32 count;
    SVECTOR vertices[1];
} MagicPoints;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;

void MagicDrawSpark(void);

#endif
