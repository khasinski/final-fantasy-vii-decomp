//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect h_blow, after its pictures and models.
#include "../magic/effect_data.h"

typedef struct MagicWork MagicWork; // of h_blow.c
typedef struct MagicSmokeWork MagicSmokeWork; // of h_blow.c
typedef struct MagicThrownWork MagicThrownWork; // of h_blow_smoke.c

extern s32 g_HBlowBurstModel[];
extern s32 g_HBlowRingModel[];
extern SpriteAnim g_MagicSmokeFrames;
extern s32 g_BattleShadowModel[];

ModelRenderDesc g_MagicBurst = {
    g_HBlowBurstModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MagicWork* g_MagicBurstWork = (MagicWork*)getScratchAddr(0);
ModelRenderDesc g_MagicRing = {g_HBlowRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MagicWork* g_MagicRingWork = (MagicWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmoke = {&g_MagicSmokeFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
MagicSmokeWork* g_MagicSmokeWork = (MagicSmokeWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShadow = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicShadowMatrix = {0};
MagicThrownWork* g_MagicThrownWork = (MagicThrownWork*)getScratchAddr(0);
SVECTOR* g_MagicCasterPos = (SVECTOR*)getScratchAddr(0);
