#ifndef MAGIC_CATASTRO_H
#define MAGIC_CATASTRO_H

#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 pad16[5];
} MagicSpriteEffect;

extern MagicSpriteEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicBeamStart;
extern SVECTOR g_MagicBeamEnd;
extern SVECTOR g_MagicBeamTarget;
extern SpriteAnim g_MagicSplashFrames;
extern s32 g_MagicHitTargets;
extern s32 g_MagicMoveTime;
extern s32 g_MagicTurnTime;
extern s32 g_MagicStayTime;

#endif
