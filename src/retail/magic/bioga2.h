#ifndef MAGIC_BIOGA2_H
#define MAGIC_BIOGA2_H

#include "bio.h"

extern SVECTOR g_MagicCenter;
extern s32 g_MagicTargets;
extern u_long g_MagicSmokeTexture[];

#define SMOKE_SHAPES 15
extern SVECTOR* g_MagicSmokeShapes[SMOKE_SHAPES];

void MagicUpdateBioga(void);

#endif
