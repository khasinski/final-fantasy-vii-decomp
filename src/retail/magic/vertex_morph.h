#ifndef RETAIL_MAGIC_VERTEX_MORPH_H
#define RETAIL_MAGIC_VERTEX_MORPH_H

#include "effect.h"

// The start of a model: its vertices.
typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

void MagicGetVertexDeltas(MagicVertexList* from, SVECTOR* to, SVECTOR* deltas);
void MagicMorphVertices(MagicVertexList* model, SVECTOR* to, SVECTOR* deltas, s32 progress);

#endif
