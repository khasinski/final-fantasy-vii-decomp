//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect tupon.
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

typedef struct TuponDebrisWork TuponDebrisWork;
typedef struct TuponFadeEffect TuponFadeEffect;
typedef struct TuponFlipWork TuponFlipWork;
typedef struct TuponGrainWork TuponGrainWork;
typedef struct TuponHoleWork TuponHoleWork;
typedef struct TuponTubeDrawWork TuponTubeDrawWork;
typedef struct TuponTubeSwayWork TuponTubeSwayWork;
typedef struct TuponWhirlWork TuponWhirlWork;

extern s32 g_TuponDustModel[];
extern s32 g_TuponWhirlModel[];
extern s32 g_TuponFlareModel[];
extern SpriteAnim g_TuponRockAnim0;
extern SpriteAnim g_TuponRockAnim1;
extern SpriteAnim g_TuponRockAnim2;
extern SpriteAnim g_TuponRockAnim3;
extern SpriteAnim g_TuponRockAnim4;
extern SpriteAnim g_TuponRockAnim5;
extern SpriteAnim g_TuponRockAnim6;
extern SpriteAnim g_TuponRockAnim7;
extern SpriteAnim g_TuponRockAnim8;
extern SpriteAnim g_TuponRockAnim9;
extern SpriteAnim g_TuponRockAnim10;
extern SpriteAnim g_TuponRockAnim11;
extern SpriteAnim g_TuponRockAnim12;
extern SpriteAnim g_TuponRockAnim13;
extern SpriteAnim g_TuponRockAnim14;
extern SpriteAnim g_TuponRockAnim15;
extern s32 g_TuponDebrisModel[];
extern s32 g_TuponDebrisModel2[];
extern s32 g_TuponDebrisModel3[];
extern s32 g_TuponGlobeModel[];
extern SpriteAnim g_MagicSmokeAnim;

MATRIX g_MagicPlace = {0};
SVECTOR g_MagicAngles = {0, 0, 0};
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE};
POLY_FT4 g_MagicBgPoly = {
    PRIM_LENGTH(9), 128, 128, 128, PRIM_POLY_FT4 | PRIM_TRANS,
    0, 0, 127, 224, 0,
    0, 0, 127, 224, TPAGE(2, 1, 0, 256),
    0, 0, 127, 224, 0,
    0, 0, 127, 224,
};
s16 g_MagicCameraScript[] = {
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, 5000, -4000, 5000),
    CAM_HOLD(CAM_TARGET, 4),
    CAM_HOLD(CAM_EYE, 4),
    CAM_MOVE_TO(CAM_TARGET, 70, 0, -2000, 2500),
    CAM_DOLLY_TO(CAM_EYE, 70, 3000, -15000, 15000),
    CAM_SET_POS(CAM_TARGET, 0, -4000, 0),
    CAM_SET_POS(CAM_EYE, 0, -4000, 7000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 5),
    CAM_EASE_TO(CAM_EYE, 25, 4, 0, -4000, 17000),
    CAM_SET_POS(CAM_TARGET, 0, -4000, 2000),
    CAM_SET_POS(CAM_EYE, -15000, -3000, 10000),
    CAM_MOVE_TO(CAM_TARGET, 35, 0, -3000, 2000),
    CAM_MOVE_TO(CAM_EYE, 35, -15000, -500, 10000),
    CAM_MOVE_TO(CAM_TARGET, 15, 0, -500, 7000),
    CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 50, 0, -3000, 7000),
    CAM_DOLLY_TO(CAM_EYE, 50, -10000, -5000, 25000),
    CAM_SET_POS(CAM_TARGET, 0, -4000, 0),
    CAM_SET_POS(CAM_EYE, -8000, -5000, 8000),
    CAM_MOVE_TO(CAM_TARGET, 30, 0, -3000, 1500),
    CAM_MOVE_TO(CAM_EYE, 30, -8500, -6000, 10000),
    CAM_HOLD(CAM_TARGET, 35),
    CAM_HOLD(CAM_EYE, 35),
    CAM_SET_POS(CAM_TARGET, 0, -10000, 7000),
    CAM_SET_POS(CAM_EYE, -30000, -10000, 7000),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_SET_POS(CAM_TARGET, 0, 0, 7000),
    CAM_SET_POS(CAM_EYE, -20000, -5000, 7000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, -20000, 7000),
    CAM_MOVE_TO(CAM_EYE, 25, -10000, -15000, 7000),
    CAM_MOVE_TO(CAM_TARGET, 50, -3000, -20000, 7000),
    CAM_MOVE_TO(CAM_EYE, 50, -10000, 0, 2000),
    CAM_SET_POS(CAM_TARGET, 0, 0, 7000),
    CAM_SET_POS(CAM_EYE, -10000, -5000, 2000),
    CAM_HOLD(CAM_TARGET, -1),
    CAM_HOLD(CAM_EYE, -1),
    CAM_END,
};
MATRIX g_MagicSpriteMatrix = {0};
TuponFadeEffect* g_MagicFadeSlot = 0;
TILE g_MagicFadeTiles[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
};
s32 g_MagicFadeFlip = 0;
CVECTOR g_MagicFarColors[6] = {
    {144, 144, 0, 0},
    {176, 176, 176, 0},
    {64, 144, 64, 0},
    {64, 64, 64, 0},
    {0, 144, 144, 0},
    {160, 0, 160, 0},
};
ModelRenderDesc g_MagicDustModel = {
    g_TuponDustModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
TuponDebrisWork* g_MagicDustWork = (TuponDebrisWork*)getScratchAddr(0);
ModelRenderDesc g_MagicWhirlModel = {
    g_TuponWhirlModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
TuponWhirlWork* g_MagicWhirlWork = (TuponWhirlWork*)getScratchAddr(0);
ModelRenderDesc g_MagicFlareModel = {
    g_TuponFlareModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SpriteAnim* g_MagicRockFrames[16] = {
    &g_TuponRockAnim0,
    &g_TuponRockAnim1,
    &g_TuponRockAnim2,
    &g_TuponRockAnim3,
    &g_TuponRockAnim4,
    &g_TuponRockAnim5,
    &g_TuponRockAnim6,
    &g_TuponRockAnim7,
    &g_TuponRockAnim8,
    &g_TuponRockAnim9,
    &g_TuponRockAnim10,
    &g_TuponRockAnim11,
    &g_TuponRockAnim12,
    &g_TuponRockAnim13,
    &g_TuponRockAnim14,
    &g_TuponRockAnim15,
};
SpriteRenderDesc g_MagicRockSprite = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR* g_MagicRockPos = (SVECTOR*)getScratchAddr(0);
SVECTOR g_MagicOriginPos = {0, -3300, 2000};
// not used
void* g_MagicUnusedRockWork = (void*)getScratchAddr(0);
s32 g_MagicTubeFlip = 0;
TuponTubeDrawWork* g_MagicTubeDrawWork = (TuponTubeDrawWork*)getScratchAddr(0);
SVECTOR g_MagicTubeSway = {0, 0, 0};
SVECTOR g_MagicTubeSwayDrift = {0, 0, 0};
// not used
SVECTOR g_MagicUnusedDrift = {500, 0, 0};
TuponTubeSwayWork* g_MagicTubeSwayWork = (TuponTubeSwayWork*)getScratchAddr(0);
// not used
void* g_MagicUnusedTubeWork = (void*)getScratchAddr(0);
MATRIX g_MagicWaveBaseMat = {{{-0x200, 0, 0}, {0, 0, 0x200}, {0, 0x200, 0}}, {0, -875, 0x2000}};
MATRIX g_MagicWaveMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
RECT g_MagicWaveRect = {896, 0, 128, 127};
ModelRenderDesc g_MagicDebrisModel = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicDebrisModels[3] = {g_TuponDebrisModel, g_TuponDebrisModel2, g_TuponDebrisModel3};
TuponDebrisWork* g_MagicDebrisWork = (TuponDebrisWork*)getScratchAddr(0);
ModelRenderDesc g_MagicGlobeModel = {g_TuponGlobeModel, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicGlobeMat = {{{0x4000, 0, 0}, {0, 0x4000, 0}, {0, 0, 0x4000}}, {0, -20000, 7000}};
MATRIX* g_MagicGlobeWork = (MATRIX*)getScratchAddr(0);
TuponFlipWork* g_MagicFlipWork = (TuponFlipWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmokeDescA = {&g_MagicSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSmokeDescB = {&g_MagicSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
TuponDebrisWork* g_MagicFallWork = (TuponDebrisWork*)getScratchAddr(0);
s32 g_MagicHoleCount = 0;
TuponHoleWork* g_MagicHoleWork = (TuponHoleWork*)getScratchAddr(0);
TuponGrainWork* g_MagicGrainWork = (TuponGrainWork*)getScratchAddr(0);
// not used
SVECTOR g_MagicUnusedPos = {0, -3000, 0};
ModelRenderDesc g_MagicBoneDesc = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32 g_MagicBoneOtFlip = 0;
MATRIX* g_MagicBoneWork = (MATRIX*)getScratchAddr(0);
SVECTOR g_MagicPassAngles = {0, 0, 0};
s32 g_MagicPassAnimPos = 0;
SVECTOR g_MagicPassStart = {7000, 1500, 20000};
SVECTOR g_MagicPassNear = {0, 1800, 20000};
SVECTOR g_MagicPassEnd = {-8000, 2100, 20000};
TILE g_MagicSkyTiles[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
};
CVECTOR g_MagicSkyColor = {0, 0, 0, PRIM_TILE | PRIM_TRANS};
s32 g_MagicSkyFlip = 0;
SVECTOR g_MagicFlarePosA = {-400, -4400, 400};
SVECTOR g_MagicFlarePosB = {400, -4400, 400};
// not used
char g_MagicSourcePath[] = "x:/master/battle/data/magic/read/tupon1.lzs";
// not used
RECT g_MagicUnusedArea = {896, 0, 128, 127};
// not used
MATRIX g_MagicUnusedMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
