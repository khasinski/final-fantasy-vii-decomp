//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect thundg1.
#include "../magic/effect_data.h"

extern u8 g_Thundg1Pages[]; // g_MagicPages of the code
extern s32 g_Thundg1RockModel[];
extern s32 g_BattleShadowModel[];
extern SpriteAnim g_Thundg1BoltSparkAnim;
extern s32 g_Thundg1BoltRingModel[];
extern s32 g_Thundg1BoltGroundModel[];

void* g_MagicPrimBuffer = g_Thundg1Pages;
MATRIX g_MagicBoltMatrix = {{{0x2500, 0, 0}, {0, 0x2500, 0}, {0, 0, 0x2500}}, {0, 0, 0}};
ModelRenderDesc g_MagicRock = {g_Thundg1RockModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicRockShadow = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicShadowMatrix = {{{0x400, 0, 0}, {0, 0x400, 0}, {0, 0, 0x400}}, {0, 0, 0}};
SpriteRenderDesc g_MagicBoltSpark = {&g_Thundg1BoltSparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicBoltRing = {
    g_Thundg1BoltRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 0, 0, 0), 0,
};
ModelRenderDesc g_MagicBoltGround = {g_Thundg1BoltGroundModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicBoltGroundMatrix = {{{0x1000, 0, 0}, {0, 0, -0x1000}, {0, 0x1000, 0}}, {0, 0, 0}};
