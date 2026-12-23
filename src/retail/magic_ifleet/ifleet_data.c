//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect ifleet, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has ifleet_data_jp.c
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/ifleet.h"

typedef struct IfleetFlightWork IfleetFlightWork; // of ifleet_flight.c
typedef struct IfleetMouthWork IfleetMouthWork; // of ifleet.c

extern u_long g_IfleetTexture[];
extern s32 g_IfleetCocoonModel[];
extern s32 g_IfleetCocoonGlowModel[];
extern SVECTOR g_IfleetCocoonShape1[];
extern SVECTOR g_IfleetCocoonShape2[];
extern SVECTOR g_IfleetCocoonShape3[];
extern SVECTOR g_IfleetCocoonShape4[];
extern SVECTOR g_IfleetCocoonShape5[];
extern SVECTOR g_IfleetCocoonShape6[];
extern SVECTOR g_IfleetCocoonShape7[];
extern SVECTOR g_IfleetCocoonShape8[];
extern SVECTOR g_IfleetCocoonShape9[];
extern s32 g_IfleetPillarModel[];
extern s32 g_IfleetShellModel[];
extern s32 g_IfleetShockModel[];
extern s32 g_IfleetChargeModel[];
extern SpriteAnim g_IfleetFlameAnim0;
extern SpriteAnim g_IfleetFlameAnim1;
extern SpriteAnim g_IfleetFlameAnim2;
extern SpriteAnim g_IfleetFlameAnim3;
extern SpriteAnim g_IfleetFlameAnim4;
extern SpriteAnim g_IfleetFlameAnim5;
extern SpriteAnim g_IfleetFlameAnim6;
extern SpriteAnim g_IfleetFlameAnim7;
extern SpriteAnim g_IfleetFlameAnim8;
extern s32 g_IfleetRingModel[];
extern SpriteAnim g_IfleetSmokeAnim;

SVECTOR* g_MagicCocoonSteps = (SVECTOR*)g_IfleetTexture;
SVECTOR g_MagicPlaceAngles = {0, 0, 0};
s16 g_MagicCameraScript1[] = {
    CAM_SET_POS(CAM_EYE, 0, -5000, 5000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_HOLD(CAM_EYE, 13),
    CAM_HOLD(CAM_TARGET, 13),
    CAM_HOLD(CAM_TARGET, 5),
    CAM_HOLD(CAM_EYE, 5),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, -3500, 0),
    CAM_MOVE_TO(CAM_EYE, 25, -1000, -1000, 5000),
    CAM_SET_POS(CAM_TARGET, 0, -3000, 0),
    CAM_SET_POS(CAM_EYE, 2000, -2000, 2000),
    CAM_HOLD(CAM_TARGET, 50),
    CAM_EASE_TO(CAM_EYE, 50, 767, 6000, -2000, 6000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 2000),
    CAM_SET_POS(CAM_EYE, -2000, -10000, -2000),
    CAM_MOVE_TO(CAM_TARGET, 21, 0, 0, 2000),
    CAM_MOVE_TO(CAM_EYE, 21, -2000, -9000, -3000),
    CAM_SET_POS(CAM_EYE, -700, -3500, 1000),
    CAM_SET_POS(CAM_TARGET, 0, -3500, 700),
    CAM_HOLD(CAM_EYE, 29),
    CAM_HOLD(CAM_TARGET, 29),
    CAM_SET_POS(CAM_TARGET, 0, -3000, 0),
    CAM_SET_POS(CAM_EYE, -7000, -3000, 1000),
    CAM_HOLD(CAM_TARGET, 18),
    CAM_HOLD(CAM_EYE, 18),
    CAM_SET_POS(CAM_TARGET, 0, 0, -5000),
    CAM_SET_POS(CAM_EYE, -6000, -3000, 3000),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, 0, 5000),
    CAM_HOLD(CAM_EYE, 20),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_MOVE_TO(CAM_TARGET, 20, -1000, 0, 5000),
    CAM_MOVE_TO(CAM_EYE, 20, -12000, -6000, 1000),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_END,
};
s16 g_MagicCameraScript2[] = {
    CAM_SET_POS(CAM_EYE, 2500, -5000, 2500),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_HOLD(CAM_EYE, 13),
    CAM_HOLD(CAM_TARGET, 13),
    CAM_HOLD(CAM_TARGET, 5),
    CAM_HOLD(CAM_EYE, 5),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, -3500, 0),
    CAM_MOVE_TO(CAM_EYE, 25, -6000, -1000, 6000),
    CAM_SET_POS(CAM_TARGET, 0, -3000, 0),
    CAM_SET_POS(CAM_EYE, -1000, -2000, 2000),
    CAM_HOLD(CAM_TARGET, 50),
    CAM_EASE_TO(CAM_EYE, 50, 767, -4000, 0, 6000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 2000),
    CAM_SET_POS(CAM_EYE, 2000, -10000, -2000),
    CAM_MOVE_TO(CAM_TARGET, 21, 0, 0, 2000),
    CAM_MOVE_TO(CAM_EYE, 21, 2000, -9000, -3000),
    CAM_SET_POS(CAM_EYE, -200, -3500, 1500),
    CAM_SET_POS(CAM_TARGET, 0, -3500, 700),
    CAM_HOLD(CAM_EYE, 29),
    CAM_HOLD(CAM_TARGET, 29),
    CAM_SET_POS(CAM_TARGET, 0, -3000, 0),
    CAM_SET_POS(CAM_EYE, -2000, -3000, 1000),
    CAM_HOLD(CAM_TARGET, 18),
    CAM_MOVE_TO(CAM_EYE, 18, -11000, -3000, 5000),
    CAM_SET_POS(CAM_TARGET, 0, 0, -5000),
    CAM_SET_POS(CAM_EYE, -5000, -1000, 7000),
    CAM_MOVE_TO(CAM_TARGET, 20, -1000, 0, 5000),
    CAM_HOLD(CAM_EYE, 20),
    CAM_HOLD(CAM_TARGET, 0),
    CAM_MOVE_TO(CAM_TARGET, 20, -1000, 0, 5000),
    CAM_MOVE_TO(CAM_EYE, 20, -12000, -2000, -6000),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_END,
};
MATRIX g_MagicSpriteMatrix = {0};
ModelRenderDesc g_MagicCocoon = {g_IfleetCocoonModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicCocoonGlow = {
    g_IfleetCocoonGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicCocoonMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
SVECTOR* g_MagicCocoonShapes[9] = {
    g_IfleetCocoonShape1, g_IfleetCocoonShape2, g_IfleetCocoonShape3, g_IfleetCocoonShape4, g_IfleetCocoonShape5,
    g_IfleetCocoonShape6, g_IfleetCocoonShape7, g_IfleetCocoonShape8, g_IfleetCocoonShape9,
};
ModelRenderDesc g_MagicPillarModel = {
    g_IfleetPillarModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicPillarMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicShell = {g_IfleetShellModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicShellAngles = {0, 0, 0};
ModelRenderDesc g_MagicShockModel = {
    g_IfleetShockModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicShockMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicCharge = {g_IfleetChargeModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicChargeMat = {{{-0x300, 0, 0}, {0, 0x300, 0}, {0, 0, -0x300}}, {0, -1000, 0}};
SpriteRenderDesc g_MagicFlameDesc = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicFlameAnims[9] = {
    &g_IfleetFlameAnim0,
    &g_IfleetFlameAnim1,
    &g_IfleetFlameAnim2,
    &g_IfleetFlameAnim3,
    &g_IfleetFlameAnim4,
    &g_IfleetFlameAnim5,
    &g_IfleetFlameAnim6,
    &g_IfleetFlameAnim7,
    &g_IfleetFlameAnim8,
};
MATRIX g_MagicFlameMat = {{{0, 0, 0x1000}, {0, 0x1000, 0}, {-0x1000, 0, 0}}, {0, 0, 0}};
POLY_FT4* g_MagicStripBuffer = (POLY_FT4*)g_IfleetTexture;
RECT g_MagicHeatTextureRect = {1022, 255, 2, 1};
// Two black texels with the transparency bit
u16 g_MagicHeatTexture[2] = {0x8000, 0x8000};
SVECTOR g_MagicIfritPos = {0, 0, 0};
IfleetFlightWork* g_MagicFlightWork = (IfleetFlightWork*)getScratchAddr(0);
ModelRenderDesc g_MagicFireball = {g_IfleetChargeModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicFireballAngles = {0x100, 0x800, 0};
VECTOR g_MagicFireballScale = {0x400, 0x400, 0x100};
MATRIX g_MagicFireballMat = {{{0x400, 0, 0}, {0, 0x400, 0}, {0, 0, 0x400}}, {0, -2500, 1500}};
MATRIX* g_MagicFireballView = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicRingModel = {g_IfleetRingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
// not used
MATRIX g_MagicUnusedRingMatrix = {0};
IfleetRingWork* g_MagicRingWork = (IfleetRingWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmoke = {&g_IfleetSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR* g_MagicSmokeWork = (SVECTOR*)getScratchAddr(0);
SVECTOR g_MagicSmokeVelocities[2] = {{-10, 0, -10}, {20, 0, -30}};
SVECTOR g_MagicMouthOffset = {0, 150, 0};
IfleetMouthWork* g_MagicMouthWork = (IfleetMouthWork*)getScratchAddr(0);
#endif
