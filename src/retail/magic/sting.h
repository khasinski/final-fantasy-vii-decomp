#ifndef RETAIL_MAGIC_STING_H
#define RETAIL_MAGIC_STING_H

#include "vertex_morph.h"

#define RIDGE_VERTICES 341
#define RIDGE_SHAPES 8 // with the one of the model, where it begins

typedef struct {
    s16 startFrame; // the actor, for those who move one
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 padE[9];
} MagicStingEffect;

extern MagicStingEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern SVECTOR* g_MagicRidgeShapes[RIDGE_SHAPES - 1];
extern s32 g_MagicRidgeModel[]; // changes its shape: the vertices move from one table to the next

void* MagicAddGroundedPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* world, MATRIX* view);
void MagicDrawDust(void);
void MagicDrawPicture(void);
void MagicDrawRidges(void);
void* MagicAddMirroredPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);

#endif
