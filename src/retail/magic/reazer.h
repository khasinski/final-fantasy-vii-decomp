#ifndef RETAIL_MAGIC_REAZER_H
#define RETAIL_MAGIC_REAZER_H

// Twelve bolts of light that fly like the missiles of Matra Magic, but all at one target.
#define MISSILE_COUNT 12
#define MISSILE_TRAIL 24
#define MISSILE_UNUSED 8
#define TUBE_SHORT
#include "matra.h"

extern s32 g_MagicTarget;
extern s16 g_MagicHitCount;
extern s16 g_MagicHeldCount;

void MagicUpdateBolt(void);

#endif
