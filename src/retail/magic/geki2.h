#ifndef RETAIL_MAGIC_GEKI2_H
#define RETAIL_MAGIC_GEKI2_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of MagicUpdateQuake: the centre of the targets, not read
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target; // never set
    s16 pad1E;
} MagicQuakeEffect;

extern MagicQuakeEffect g_BattleEffectSlots[];
extern s32 g_MagicDustFrameCount; // of the animation of g_MagicDust
extern VECTOR g_MagicDomeScale;
extern ModelRenderDesc g_MagicDome;
extern s32* g_MagicDomeModels[4];
extern SpriteRenderDesc g_MagicDust;
extern VECTOR g_MagicRingScale;
extern ModelRenderDesc g_MagicRing;
extern VECTOR g_MagicCrackScale;
extern SVECTOR g_MagicCrackRotation;
extern ModelRenderDesc g_MagicCrack;
extern s32* g_MagicCrackModels[4];
extern MagicQuakeEffect g_BattleDetachedSlots[];
extern SpriteRenderDesc g_MagicStone;
extern s16 g_MagicTargets;

void MagicDrawDome(void);
void MagicDrawDust(void);
void MagicDrawPuff(void);
void MagicDrawColumn(void);
void MagicDrawRing(void);
void MagicDrawCrack(void);

#endif
