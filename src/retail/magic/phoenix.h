#ifndef MAGIC_PHOENIX_H
#define MAGIC_PHOENIX_H

#include "effect.h"

// Phoenix: a flame falls and waves run over the ground, pillars of fire bring the bird up, it bursts into sparks, and
// a second bird passes through the sky over the targets.

// The slot of all tasks: models, sprites and the sequence.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a feather and a ray: the rotation; of the bird: where its head is
    s16 scale;
    s16 spin;
    s16 pad18[4];
} MagicPhoenixEffect;

extern MagicPhoenixEffect g_BattleEffectSlots[];
extern u_long g_MagicTextures[];
extern MATRIX g_MagicLocal; // of the scene: at the bird, turned towards the targets
extern MATRIX g_MagicView;  // the scene as the camera sees it
extern SVECTOR g_MagicAngles;
extern SVECTOR g_MagicModelPos; // of the bird's model, in the scene
extern s32 g_MagicTargets;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

#endif
