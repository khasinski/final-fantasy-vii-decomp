#ifndef MAGIC_BIOGA1_H
#define MAGIC_BIOGA1_H

#include "bio.h"

// Poison boils up in a dome over the target, while gas in four swaying layers and bubbles rise
// from it.

#define DOME_VERTEX_COUNT 326
#define SHADE_COUNT 15
#define LAYER_COUNT 4

extern MagicVertexList* g_MagicLayerModels[LAYER_COUNT];
extern MagicVertexList* g_MagicLayerShapes[LAYER_COUNT];

void MagicDrawLayer(void);
void MagicDrawDome(void);

#endif
