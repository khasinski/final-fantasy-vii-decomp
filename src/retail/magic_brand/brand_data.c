//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect brand, after its pictures and models.
#include "../magic/effect_data.h"

extern SpriteAnim g_BrandSlashAnim;
extern SpriteAnim g_BrandSmokeAAnim;
extern s32 g_BrandRingModel[];
extern s32 g_BrandWaveModel[];

SpriteRenderDesc g_MagicSlash = {&g_BrandSlashAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
VECTOR g_MagicSlashScale = {0x3000, 0x3000, 0x3000};
SpriteRenderDesc g_MagicSmoke = {&g_BrandSmokeAAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicRing = {g_BrandRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicWave = {g_BrandWaveModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
