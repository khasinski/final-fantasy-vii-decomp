//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect freeze, after its pictures and models.
#include "../magic/effect_data.h"

extern SpriteAnim g_FreezeFlakeAnim;
extern s32 g_FreezeIceModel[];
extern s32 g_FreezeFlareModel[];
extern s32 g_FreezeWaveModel[];
extern s32 g_FreezePillarModel[];
extern s32 g_FreezeRingModel[];
extern SpriteAnim g_MagicPuffFrames;

SpriteRenderDesc g_MagicFlake = {&g_FreezeFlakeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicIce = {g_FreezeIceModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicIceMatrix = {{{1104, 0, 0}, {0, 1104, 0}, {0, 0, 1104}}, {0, 0, 0}};
ModelRenderDesc g_MagicFlare = {g_FreezeFlareModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicFlareMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicWave = {g_FreezeWaveModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicWaveMatrix = {0};
ModelRenderDesc g_MagicPillar = {g_FreezePillarModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicPillarMatrix = {0};
ModelRenderDesc g_MagicRing = {g_FreezeRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicRingMatrix = {0};
SpriteRenderDesc g_MagicPuff = {&g_MagicPuffFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
