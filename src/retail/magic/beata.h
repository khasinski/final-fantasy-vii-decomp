#ifndef MAGIC_BEATA_H
#define MAGIC_BEATA_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 size;
    s16 sparkCount; // the sparks already set off
    s16 pad14[6];
} MagicAeroEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// The wind near a point.
typedef struct {
    SVECTOR pos;
    SVECTOR speed;
} MagicFlow;

extern MagicAeroEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;

void MagicDrawWall(void);
void MagicDrawCore(void);
void MagicUpdateSparks(void);
void MagicInitSparks(void);

#endif
