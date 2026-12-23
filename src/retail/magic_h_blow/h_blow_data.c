//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect h_blow, after its pictures and models.
#include "../magic/effect_data.h"

extern s32 g_HBlowBurstModel[];
extern s32 g_HBlowRingModel[];
extern SpriteAnim g_HBlowSmokeFrames; // g_MagicSmokeFrames of the code
extern s32 g_BattleShadowModel[];

ModelRenderDesc g_MagicBurst = {
    g_HBlowBurstModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
void* g_MagicBurstWork = (void*)getScratchAddr(0);
ModelRenderDesc g_MagicRing = {g_HBlowRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
void* g_MagicRingWork = (void*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmoke = {&g_HBlowSmokeFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
void* g_MagicSmokeWork = (void*)getScratchAddr(0);
ModelRenderDesc g_MagicShadow = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicShadowMatrix = {0};
void* g_MagicThrownWork = (void*)getScratchAddr(0);
SVECTOR* g_MagicCasterPos = (SVECTOR*)getScratchAddr(0);
