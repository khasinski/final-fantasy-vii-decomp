#ifndef RETAIL_MAGIC_GEKI2_H
#define RETAIL_MAGIC_GEKI2_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // of MagicUpdateQuake: where the caster is, not read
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
extern VECTOR g_MagicTubeScale;
extern SVECTOR g_MagicTubeRotation;
extern ModelRenderDesc g_MagicTube;
extern s32* g_MagicTubeModels[4];
extern MagicQuakeEffect g_BattleDetachedSlots[];
extern SpriteRenderDesc g_MagicStone;
extern s16 g_MagicTargets;
extern s32 g_Geki2DomeModel1[];
extern s32 g_Geki2DomeModel2[];
extern s32 g_Geki2DomeModel3[];
extern s32 g_Geki2DomeModel4[];
extern s32 g_Geki2RingModel[];
extern s32 g_Geki2TubeModel1[];
extern s32 g_Geki2TubeModel2[];
extern s32 g_Geki2TubeModel3[];
extern s32 g_Geki2TubeModel4[];

void MagicDrawDome(void);
void MagicDrawDust(void);
void MagicDrawPuff(void);
void MagicDrawColumn(void);
void MagicDrawRing(void);
void MagicDrawTube(void);
void MagicUpdateQuake(void);
void MagicDrawFocus(void);
void MagicDrawRock(void);
void MagicDrawStone(void);

#endif
