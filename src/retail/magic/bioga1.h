#ifndef MAGIC_BIOGA1_H
#define MAGIC_BIOGA1_H

#include "bio.h"

// Poison boils in a dome at the target, while four layers of gas sway around it and bubbles rise from the ground.

#define DOME_VERTEX_COUNT 326
#define SHADE_COUNT 15
#define LAYER_COUNT 4

extern s32* g_MagicLayerModels[LAYER_COUNT];
extern s32* g_MagicLayerShapes[LAYER_COUNT];

void MagicDrawLayer(void);
void MagicDrawDome(void);

#endif
