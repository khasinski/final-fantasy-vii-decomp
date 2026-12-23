#ifndef MAGIC_H_BLOW_H
#define MAGIC_H_BLOW_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of the trail of rings: how many there are
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the thrown target: its velocity
    SVECTOR offset;   // from its root to its middle
    s16 scale;
    s16 pad1E;
} MagicBlowEffect;

extern MagicBlowEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern SVECTOR g_MagicTargetRoot;
extern u8 g_MagicTargetFlags;
extern MATRIX g_MagicView;

void MagicDrawBurst(void);
void MagicUpdateRings(void);
void MagicDrawSmoke(void);
void MagicSpawnSmoke(void);
void MagicUpdateThrown(void);

#endif
