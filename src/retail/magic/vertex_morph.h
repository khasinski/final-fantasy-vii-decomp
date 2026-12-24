#ifndef RETAIL_MAGIC_VERTEX_MORPH_H
#define RETAIL_MAGIC_VERTEX_MORPH_H

#include "effect.h"

void MagicGetVertexDeltas(s32* from, SVECTOR* to, SVECTOR* deltas);
void MagicMorphVertices(s32* model, SVECTOR* to, SVECTOR* deltas, s32 progress);

#endif
