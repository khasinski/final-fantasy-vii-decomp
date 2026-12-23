#ifndef RETAIL_MAGIC_STING_H
#define RETAIL_MAGIC_STING_H

#include "effect.h"

#define SWIRL_VERTICES 341
#define SWIRL_SHAPES 8 // with the one of the model, where it begins

typedef struct {
    s16 startFrame; // the actor, for those who move one
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 padE[9];
} MagicStingEffect;

// The swirl changes its shape: the vertices move from one table to the next.
typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[SWIRL_VERTICES];
} MagicSwirlModel;

extern MagicStingEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern SVECTOR* g_MagicSwirlShapes[SWIRL_SHAPES - 1];
extern MagicSwirlModel g_MagicSwirlModel;

void* MagicAddGroundedPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* world, MATRIX* view);
void MagicDrawDust(void);
void MagicDrawPicture(void);
void MagicDrawSwirl(void);
void MagicStartShape(MagicSwirlModel* model, SVECTOR* shape, SVECTOR* deltas);
void MagicBlendShape(MagicSwirlModel* model, SVECTOR* shape, SVECTOR* deltas, s32 amount);
void* MagicAddMirroredPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim);

#endif
