#ifndef MAGIC_MODEL_CUE_H
#define MAGIC_MODEL_CUE_H

#include "model_prims.h"

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    void* prim;
    u32 tpage; // in the upper half
    s32 opz;
    s32 pad18;
    s32 otz;
    s32 pad20;
    u32 grey;
    s32 unused;
    SVECTOR vertices[4];
} ModelCueWork;

#define MODEL_CUE_WORK ((ModelCueWork*)0x1F800000)

void* MagicAddCuedModel(ModelCueWork* work, s32 depth);

#endif
