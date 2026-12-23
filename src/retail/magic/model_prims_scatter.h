#ifndef MAGIC_MODEL_PRIMS_SCATTER_H
#define MAGIC_MODEL_PRIMS_SCATTER_H

#include "effect.h"

// The first Japanese release takes a table of pointers to the buckets.
#ifdef RETAIL_JP
typedef u_long* ScatterBucket;
#else
typedef u_long ScatterBucket;
#endif

// Draws a model whose triangles fly apart: see model_prims_scatter.c.
void* MagicAddScatteredPrims(ModelRenderDesc* desc, ScatterBucket* ot, s32 shift, void* buffer, SVECTOR* offset, MATRIX* view,
                             MATRIX* local);

#endif
