//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect climb, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/wpsi.h"

typedef struct MagicFlashWork MagicFlashWork; // of climb_start.c

extern SpriteAnim g_MagicFlashFrames;

CVECTOR g_MagicTrailColor = {255, 0, 128, 0};
SVECTOR g_MagicBladeEnds[2] = {{0, 0, 0}, {0, 0, -1000}};
MagicTrailWork* g_MagicTrailWork = (MagicTrailWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicFlash = {&g_MagicFlashFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
MagicFlashWork* g_MagicFlashWork = (MagicFlashWork*)getScratchAddr(0);
