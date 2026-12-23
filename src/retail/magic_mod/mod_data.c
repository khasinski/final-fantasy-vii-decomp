//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect mod, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/mod.h"

extern SpriteAnim g_ModPuffAnim0;
extern SpriteAnim g_ModPuffAnim1;
extern SpriteAnim g_ModPuffAnim2;
extern s32 g_ModSegmentModel1[];
extern s32 g_ModSegmentModel2[];
extern s32 g_ModSegmentModel3[];
extern s32 g_ModSegmentModel4[];
extern s32 g_ModSegmentModel5[];
extern s32 g_ModSegmentModel6[];
extern s32 g_ModSegmentModel7[];
extern s32 g_ModSegmentModel8[];
extern s32 g_ModSegmentModel9[];
extern s32 g_ModSegmentModel10[];
extern s32 g_ModSegmentModel11[];
extern s32 g_ModSegmentModel12[];
extern s32 g_ModSegmentModel13[];
extern s32 g_ModSegmentModel14[];
extern s32 g_ModHeadModel1[];
extern s32 g_ModHeadModel2[];
extern s32 g_ModHeadModel3[];
extern s32 g_ModHeadLightsModel1[];
extern s32 g_ModHeadLightsModel2[];
extern s32 g_ModHeadLightsModel3[];
extern s32 g_ModShadowModel[];
extern SpriteAnim g_ModRingAnim0;
extern SpriteAnim g_ModRingAnim1;

s16 g_MagicTrailCursor = 0;
SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicPuffAnims[3] = {&g_ModPuffAnim0, &g_ModPuffAnim1, &g_ModPuffAnim2};
// not used
SVECTOR g_MagicUnusedAngles = {0, 0, 0};
ModelRenderDesc g_MagicSegment = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicSegmentModels[SEGMENT_COUNT] = {
    g_ModSegmentModel1, g_ModSegmentModel2, g_ModSegmentModel3, g_ModSegmentModel4, g_ModSegmentModel5,
    g_ModSegmentModel6, g_ModSegmentModel7, g_ModSegmentModel8, g_ModSegmentModel9, g_ModSegmentModel10,
    g_ModSegmentModel11, g_ModSegmentModel12, g_ModSegmentModel13, g_ModSegmentModel14,
};
s32* g_MagicHeadModels[4] = {g_ModSegmentModel1, g_ModHeadModel1, g_ModHeadModel2, g_ModHeadModel3};
s32* g_MagicHeadLights[3] = {g_ModHeadLightsModel1, g_ModHeadLightsModel2, g_ModHeadLightsModel3};
s16 g_MagicSegmentLevel = 0;
s16 g_MagicSegmentScales[SEGMENT_COUNT] = {
    0x2800, 0x2800, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
};
ModelRenderDesc g_MagicShadow = {g_ModShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicShadowAngles = {0, 0, 0};
SpriteRenderDesc g_MagicRing = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicRingAnims[2] = {&g_ModRingAnim0, &g_ModRingAnim1};
