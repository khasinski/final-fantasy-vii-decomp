//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect odin1, after its pictures and models.
#define CAM_NO_PROJECTION
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

typedef struct MagicBandWork MagicBandWork;
typedef struct MagicBeamWork MagicBeamWork;
typedef struct MagicParticle MagicParticle;
typedef struct MagicRainWork MagicRainWork;
typedef struct MagicSmokeWork MagicSmokeWork;
typedef struct MagicSpearWork MagicSpearWork;
typedef struct MagicSpriteWork MagicSpriteWork;
typedef struct MagicSwirlWork MagicSwirlWork;

extern u8 g_Odin1Texture[];
extern SpriteAnim g_Odin1UnusedCloudAnim;
extern SpriteAnim g_Odin1SmokeFrames; // g_MagicSmokeFrames of the code
extern s32 g_Odin1ShellModel[]; // g_MagicShellModel of the code
extern s32 g_Odin1CoreModel[]; // g_MagicCoreModel of the code
extern s32 g_Odin1SparkModel[];
extern s32 g_Odin1PillarModel[];
extern s32 g_Odin1GlareModel[];
extern s32 g_Odin1SkyModel[];
extern SpriteAnim g_Odin1SplashFrames; // g_MagicSplashFrames of the code
extern s32 g_Odin1SpearModel[];
extern s32 g_Odin1SpearShineModel[];

MagicSpriteWork* g_MagicSpriteWork = (MagicSpriteWork*)getScratchAddr(0);
MagicBandWork* g_MagicBandWork = (MagicBandWork*)getScratchAddr(0);
s16 g_MagicCameraNear[] = {
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, -3000, -1000, 8000),
    CAM_HOLD(CAM_TARGET, 69),
    CAM_HOLD(CAM_EYE, 69),
    CAM_SET_POS(CAM_TARGET, 0, 0, 1000),
    CAM_SET_POS(CAM_EYE, -10000, -5000, 12000),
    CAM_MOVE_TO(CAM_TARGET, 30, 0, -1500, -500),
    CAM_MOVE_TO(CAM_EYE, 30, -5000, -5000, 3000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, 0, -500, 5000),
    CAM_HOLD(CAM_TARGET, 60),
    CAM_MOVE_TO(CAM_EYE, 60, 10000, -1000, 8000),
    CAM_SET_POS(CAM_TARGET, 0, -2300, -400),
    CAM_SET_POS(CAM_EYE, -400, -2300, 100),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -1800, -500),
    CAM_DOLLY_TO(CAM_EYE, 45, -5000, -500, 5000),
    CAM_SET_POS(CAM_TARGET, 0, -2500, -1000),
    CAM_SET_POS(CAM_EYE, -2000, -800, -1000),
    CAM_HOLD(CAM_TARGET, 12),
    CAM_MOVE_TO(CAM_EYE, 12, -4000, -500, -2500),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -500, -5000, 500),
    CAM_HOLD(CAM_TARGET, 18),
    CAM_EASE_TO(CAM_EYE, 18, 928, 0, -25000, 1500),
    CAM_SET_POS(CAM_TARGET, 0, -20000, 0),
    CAM_SET_POS(CAM_EYE, 0, -18000, -4000),
    CAM_HOLD(CAM_TARGET, 35),
    CAM_MOVE_TO(CAM_EYE, 35, 0, -18500, -3000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 3000),
    CAM_SET_POS(CAM_EYE, 0, -5000, -10000),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, 0, 3400),
    CAM_SET_POS(CAM_EYE, 0, -30000, 6400),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_EASE_TO(CAM_EYE, 15, -640, 0, -10000, 4400),
    CAM_SET_POS(CAM_TARGET, 0, -8000, 3000),
    CAM_SET_POS(CAM_EYE, 0, -2000, 12000),
    CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, -1000, 5000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_END,
};
s16 g_MagicCameraFar[] = {
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, -3000, -1000, 8000),
    CAM_HOLD(CAM_TARGET, 69),
    CAM_HOLD(CAM_EYE, 69),
    CAM_SET_POS(CAM_TARGET, 0, 0, 1000),
    CAM_SET_POS(CAM_EYE, -10000, -5000, 12000),
    CAM_MOVE_TO(CAM_TARGET, 30, 0, -1500, -500),
    CAM_MOVE_TO(CAM_EYE, 30, -5000, -5000, 3000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, 0, -500, 5000),
    CAM_HOLD(CAM_TARGET, 60),
    CAM_MOVE_TO(CAM_EYE, 60, 10000, -1000, 8000),
    CAM_SET_POS(CAM_TARGET, 0, -2300, -400),
    CAM_SET_POS(CAM_EYE, -400, -2300, 100),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -1800, -500),
    CAM_DOLLY_TO(CAM_EYE, 45, -5000, -500, 5000),
    CAM_SET_POS(CAM_TARGET, 0, -2500, -1000),
    CAM_SET_POS(CAM_EYE, -2000, -800, -1000),
    CAM_HOLD(CAM_TARGET, 12),
    CAM_MOVE_TO(CAM_EYE, 12, -4000, -500, -2500),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -500, -5000, 500),
    CAM_HOLD(CAM_TARGET, 18),
    CAM_EASE_TO(CAM_EYE, 18, 928, 0, -25000, 1500),
    CAM_SET_POS(CAM_TARGET, 0, -20000, 0),
    CAM_SET_POS(CAM_EYE, 0, -18000, -4000),
    CAM_HOLD(CAM_TARGET, 35),
    CAM_MOVE_TO(CAM_EYE, 35, 0, -18500, -3000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 3000),
    CAM_SET_POS(CAM_EYE, 0, -5000, -10000),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, 0, 3400),
    CAM_SET_POS(CAM_EYE, 0, -30000, 6400),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_EASE_TO(CAM_EYE, 15, -640, 0, -10000, 4400),
    CAM_SET_POS(CAM_TARGET, 0, -8000, 3000),
    CAM_SET_POS(CAM_EYE, 0, -2000, 12000),
    CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, -1000, 5000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_END,
};
MagicParticle* g_MagicParticles = (MagicParticle*)g_Odin1Texture;
MATRIX g_MagicSpriteMatrix = {0};
// not used
SpriteRenderDesc g_MagicUnusedCloud = {&g_Odin1UnusedCloudAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
// not used
MATRIX g_MagicUnusedCloudMatrix = {{{0x1000, 0, 0}, {0, 0, -0x1000}, {0, 0x1000, 0}}, {0, 0, 0}};
MagicRainWork* g_MagicRainWork = (MagicRainWork*)getScratchAddr(0);
s32 g_MagicRainNext = 0;
SpriteRenderDesc g_MagicSwirl = {&g_Odin1SmokeFrames, {32, 32, 32, SPRITE_POLY_TRANS}};
MATRIX g_MagicSwirlMatrix = {{{0x2000, 0, 0}, {0, 0x2000, 0}, {0, 0, 0x2000}}, {0, 0, 0}};
MagicSwirlWork* g_MagicSwirlWork = (MagicSwirlWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicMist = {&g_Odin1SmokeFrames, {32, 32, 32, SPRITE_POLY_TRANS}};
MATRIX g_MagicMistMatrix = {{{0x2000, 0, 0}, {0, 0x2000, 0}, {0, 0, 0x2000}}, {0, 0, 0}};
MagicSmokeWork* g_MagicMistWork = (MagicSmokeWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicDust = {&g_Odin1SmokeFrames, {32, 32, 32, SPRITE_POLY_TRANS}};
MATRIX g_MagicDustMatrix = {{{0x2000, 0, 0}, {0, 0x2000, 0}, {0, 0, 0x2000}}, {0, 0, 0}};
MagicSmokeWork* g_MagicDustWork = (MagicSmokeWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShell = {g_Odin1ShellModel, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicCore = {
    g_Odin1CoreModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicShellMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, -20000, 0}};
MATRIX g_MagicCoreMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {-100, -19850, 0}};
TILE g_MagicMorphFlash[2] = {
    {PRIM_LENGTH(3), 64, 192, 255, PRIM_TILE, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 64, 192, 255, PRIM_TILE, 0, 0, 320, 166},
};
CVECTOR g_MagicMorphFlashColor = {0, 0, 0, 0};
// not used
s32 g_MagicUnusedMorph = 0;
s32 g_MagicMorphFlashIndex = 0;
ModelRenderDesc g_MagicSpark = {g_Odin1SparkModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicPillar = {g_Odin1PillarModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicPillarMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 3400}};
ModelRenderDesc g_MagicGlare = {
    g_Odin1GlareModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicSky = {
    g_Odin1SkyModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicSkyMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, -2000, -3000}};
MATRIX* g_MagicSkyView = (MATRIX*)getScratchAddr(0);
SVECTOR g_MagicBladeCorners[4] = {{2000, 0, -100}, {2000, 0, 100}, {4000, 0, -300}, {4000, 0, 300}};
MagicBeamWork* g_MagicBladeWork = (MagicBeamWork*)getScratchAddr(0);
SVECTOR g_MagicRayCorners[3] = {{0, 0, 0}, {3000, 0, -300}, {3000, 0, 300}};
MagicBeamWork* g_MagicRayWork = (MagicBeamWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSplash = {&g_Odin1SplashFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
s16 g_MagicFlashFrames[8] = {20, 43, 80, 83, 105, 150, 196, -1};
TILE g_MagicFlashTiles[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
};
s32 g_MagicFlashBuffer = 0;
s32 g_MagicFlashLevel = 0;
ModelRenderDesc g_MagicSpear = {g_Odin1SpearModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicSpearShine = {
    g_Odin1SpearShineModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicSpearMatrix = {{{0x1000, 0, 0}, {0, -0x1000, 0}, {0, 0, -0x1000}}, {0, 0, 0}};
MATRIX g_MagicSpearOffset = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
SVECTOR g_MagicSpearEnds[2] = {{0, -2515, 0}, {0, 2681, 0}};
s32 g_MagicSpearTrailStep = 0;
s32 g_MagicSpearHasTrail = 0;
MagicSpearWork* g_MagicSpearWork = (MagicSpearWork*)getScratchAddr(0);
SVECTOR g_MagicRiderPos = {0, -1000, -3000};
SVECTOR* g_MagicRiderWork = (SVECTOR*)getScratchAddr(0);
SVECTOR g_MagicSparkPos[4] = {{-200, 0, 3200}, {200, -200, 3400}, {-250, -400, 3500}, {50, -600, 3600}};
s16 g_MagicSparkScales[4] = {0x300, 0x400, 0x500, 0x400};
