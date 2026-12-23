//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect phoenix.
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

typedef struct MagicBurstSpark MagicBurstSpark;
typedef struct MagicHaloWork MagicHaloWork;
typedef struct MagicLightWork MagicLightWork;
typedef struct MagicWork MagicWork;

extern u_long g_PhoenixTextures[]; // g_MagicTextures of the code
extern SpriteAnim g_PhoenixSparkleAnim;
extern SpriteAnim g_PhoenixFlameAnim;
extern s32 g_MagicPillarInside[];
extern s32 g_PhoenixGlowModel[];
extern s32 g_PhoenixBirdModel[];
extern s32 g_PhoenixBirdHeadModel[];
extern SpriteAnim g_PhoenixWaveAnim;
extern s32 g_PhoenixHaloModel[];

MATRIX g_MagicLocal = {0};
SVECTOR g_MagicAngles = {0, 0, 0};
SVECTOR g_MagicEggPos = {0, -1000, 0};
MagicBurstSpark* g_MagicBurst = (MagicBurstSpark*)g_PhoenixTextures;
s16 g_MagicCameraScriptA[] = {
    CAM_SET_POS(CAM_TARGET, 0, -2500, 0),
    CAM_SET_POS(CAM_EYE, -1500, -2000, 1500),
    CAM_HOLD(CAM_TARGET, 14),
    CAM_HOLD(CAM_EYE, 14),
    CAM_MOVE_TO(CAM_TARGET, 15, 0, 0, 0),
    CAM_HOLD(CAM_EYE, 15),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_MOVE_TO(CAM_EYE, 25, -3000, -500, 3000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_MOVE_TO(CAM_EYE, 20, -5000, -1000, 5000),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -3000, 0),
    CAM_DOLLY_TO(CAM_EYE, 45, 0, -2000, 7000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_EASE_TO(CAM_TARGET, 5, 767, 0, -1500, 0),
    CAM_EASE_TO(CAM_EYE, 5, 767, 0, 0, 15000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -5000, 0),
    CAM_MOVE_TO(CAM_EYE, 45, 0, 0, 10000),
    CAM_SET_POS(CAM_TARGET, -500, 0, 6000),
    CAM_SET_POS(CAM_EYE, -8000, -7000, 10000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
};
s16 g_MagicCameraScriptB[] = {
    CAM_SET_POS(CAM_TARGET, 0, -2500, 0),
    CAM_SET_POS(CAM_EYE, -1500, -2000, 0),
    CAM_HOLD(CAM_TARGET, 14),
    CAM_HOLD(CAM_EYE, 14),
    CAM_MOVE_TO(CAM_TARGET, 15, 0, 0, 0),
    CAM_HOLD(CAM_EYE, 15),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_MOVE_TO(CAM_EYE, 25, -3000, -500, -1000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_MOVE_TO(CAM_EYE, 20, -5000, -1000, -4000),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -3000, 0),
    CAM_DOLLY_TO(CAM_EYE, 45, 0, -2000, 7000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_EASE_TO(CAM_TARGET, 5, 767, 0, -1500, 0),
    CAM_EASE_TO(CAM_EYE, 5, 767, 0, 0, 15000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -5000, 0),
    CAM_MOVE_TO(CAM_EYE, 45, 0, 0, 10000),
    CAM_SET_POS(CAM_TARGET, -500, 0, 6000),
    CAM_SET_POS(CAM_EYE, -8000, -7000, 10000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
};
MATRIX g_MagicSpriteMatrix = {0};
SpriteRenderDesc g_MagicSparkle = {&g_PhoenixSparkleAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicFlame = {&g_PhoenixFlameAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicPillar = {g_MagicPillarInside, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicEmber = {&g_PhoenixFlameAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicFeatherCorners[4] = {{-100, -1000, 0}, {100, -1000, 0}, {-100, 0, 0}, {100, 0, 0}};
// not used
CVECTOR g_MagicFeatherColor = {128, 128, 64, PRIM_POLY_F4 | PRIM_TRANS};
s32 g_MagicFeather = 0;
ModelRenderDesc g_MagicGlow = {
    g_PhoenixGlowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicBird = {
    g_PhoenixBirdModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicBirdHead = {
    g_PhoenixBirdHeadModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
VECTOR g_MagicBirdScale = {0x4000, 0x4000, 0x6000};
SVECTOR g_MagicBirdAngles = {-128, 0, 0};
SVECTOR g_MagicBirdStep = {0, 0, 0x600};
SVECTOR g_MagicRayPoints[3] = {{-50, -3000, 0}, {50, -3000, 0}, {0, 0, 0}};
s32 g_MagicRayAngle = 0;
SpriteRenderDesc g_MagicWave = {&g_PhoenixWaveAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicWaveAngles = {-128, 0, 0};
MagicWork* g_MagicWaveWork = (MagicWork*)getScratchAddr(0);
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicStageMat[2] = {
    {{{0x1000, 0, 0}, {0, 0, -0x1000}, {0, 0x1000, 0}}, {0, 0, 0}},
    {{{-0x1000, 0, 0}, {0, 0, 0x1000}, {0, 0x1000, 0}}, {0, 0, 0}},
};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE};
s32 g_MagicSkyBuffer = 0;
MagicLightWork* g_MagicEggWork = (MagicLightWork*)getScratchAddr(0);
ModelRenderDesc g_MagicHalo = {
    g_PhoenixHaloModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicHaloMatrix = {0};
MagicHaloWork* g_MagicHaloWork = (MagicHaloWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicBurstSprite = {&g_PhoenixFlameAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicScreen = {0, 0, 0};
RECT g_MagicScreenArea = {768, 0, 192, 192};
SVECTOR g_MagicSeat[2] = {{0, 200, 0}, {0, -800, 1500}};
MagicWork* g_MagicWork = (MagicWork*)getScratchAddr(0);
