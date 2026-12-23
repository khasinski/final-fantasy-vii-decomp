//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect vahamut2, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"
#include "../magic/vahamut2.h"

#define SUMMON 3

typedef struct Vahamut2Tumble Vahamut2Tumble; // of vahamut2_debris.c

extern s32 g_MagicGroundModel[];
extern SpriteAnim g_Vahamut2SmokeAnim;
extern SpriteAnim g_Vahamut2DustAnim;
extern s32 g_Vahamut2DomeModel[];
extern s32 g_Vahamut2FlareGlowModel[];
extern s32 g_Vahamut2OverlayModel[];
extern s32 g_Vahamut2ShaftModel[];
extern s32 g_Vahamut2PlanetModel[];
extern s32 g_BattleShadowModel[];
extern SpriteAnim g_Vahamut2OrbAnim;
extern s32 g_Vahamut2BallModel[];
extern s32 g_Vahamut2RingModel[];
extern s32 g_Vahamut2BeamModel[];
extern Vahamut2Tumble g_Vahamut2Tumbles[];
extern s32 g_Vahamut2ImpactModel[];

SVECTOR g_MagicPlaceAngle = {0, 0, 0};
MATRIX g_MagicPlace = {0};
SVECTOR g_MagicChargePos = {0, -1500, -7500};
MATRIX g_MagicSpriteMatrix = {0};
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 0, 0};
POLY_FT4 g_MagicBgPoly = {
    PRIM_LENGTH(9), 128, 128, 128, PRIM_POLY_FT4 | PRIM_TRANS,
    0, 0, 127, 243, 0,
    0, 0, 127, 243, TPAGE(2, 1, 0, 256),
    0, 0, 127, 243, 0,
    0, 0, 127, 243, 0,
};
Vahamut2FaceWork* g_MagicFaceWork = (Vahamut2FaceWork*)getScratchAddr(192);
s16 g_MagicPathA[] = {
    CAM_RELEASE(CAM_TARGET, 4),
    CAM_RELEASE(CAM_EYE, 4),
    CAM_SET_POS(CAM_TARGET, 0, 1000, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -10000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, -2000, 0),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -8000, -30000, -10000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_PROJECTION(0, 96),
    CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, 0, 0, 5000),
    CAM_MOVE_TO(CAM_TARGET, 100, 0, -15000, 0),
    CAM_HOLD(CAM_EYE, 100),
    CAM_PROJECTION(0, 256),
    CAM_SET_POS(CAM_TARGET, 5000, 8000, 0),
    CAM_MOVE_TO(CAM_TARGET, 55, 1000, -1000, -2000),
    CAM_SET_POS(CAM_EYE, -3000, -3000, 3000),
    CAM_MOVE_TO(CAM_EYE, 55, -5000, -10000, -6000),
    CAM_PROJECTION(0, 512),
    CAM_SET_POS(CAM_TARGET, 0, 2000, -30000),
    CAM_MOVE_TO(CAM_TARGET, 93, 0, 0, -5000),
    CAM_SET_POS(CAM_EYE, 5000, -1000, 0),
    CAM_MOVE_TO(CAM_EYE, 93, -15000, -8000, 25000),
    CAM_SET_POS(CAM_TARGET, 0, -1500, -7500),
    CAM_SET_POS(CAM_EYE, 15000, 3500, 7500),
    CAM_HOLD(CAM_TARGET, 70),
    CAM_MOVE_TO(CAM_EYE, 70, 2000, -1500, -6000),
    CAM_SET_POS(CAM_TARGET, 0, -1500, -7500),
    CAM_SET_POS(CAM_EYE, 2000, -1500, -6000),
    CAM_HOLD(CAM_TARGET, 42),
    CAM_MOVE_TO(CAM_EYE, 42, -3000, -500, -4500),
    CAM_MOVE_TO(CAM_TARGET, 50, 0, -500, 2500),
    CAM_MOVE_TO(CAM_EYE, 50, -4500, 200, 12500),
    CAM_SET_POS(CAM_TARGET, 0, 1000, 0),
    CAM_SET_POS(CAM_EYE, -30000, -2000, 10000),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -20000, -3000),
    CAM_SET_POS(CAM_EYE, 0, 0, 0),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, -13000, -8000, -15000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_END,
};
s16 g_MagicPathB[] = {
    CAM_RELEASE(CAM_TARGET, 4),
    CAM_RELEASE(CAM_EYE, 4),
    CAM_SET_POS(CAM_TARGET, 0, 1000, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -10000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, -2000, 0),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -8000, -30000, -10000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_PROJECTION(0, 96),
    CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, 0, 0, 5000),
    CAM_MOVE_TO(CAM_TARGET, 100, 0, -15000, 0),
    CAM_HOLD(CAM_EYE, 100),
    CAM_PROJECTION(0, 256),
    CAM_SET_POS(CAM_TARGET, 5000, 8000, 0),
    CAM_MOVE_TO(CAM_TARGET, 55, 1000, -1000, -2000),
    CAM_SET_POS(CAM_EYE, -3000, -3000, 3000),
    CAM_MOVE_TO(CAM_EYE, 55, -5000, -10000, -6000),
    CAM_PROJECTION(0, 512),
    CAM_SET_POS(CAM_TARGET, 0, 2000, -30000),
    CAM_MOVE_TO(CAM_TARGET, 93, 0, 0, -5000),
    CAM_SET_POS(CAM_EYE, 5000, -1000, 0),
    CAM_MOVE_TO(CAM_EYE, 93, -15000, -8000, 25000),
    CAM_SET_POS(CAM_TARGET, 0, -1500, -7500),
    CAM_SET_POS(CAM_EYE, 15000, 3500, 7500),
    CAM_HOLD(CAM_TARGET, 70),
    CAM_MOVE_TO(CAM_EYE, 70, 2000, -1500, -6000),
    CAM_SET_POS(CAM_TARGET, 0, -1500, -7500),
    CAM_SET_POS(CAM_EYE, 2000, -1500, -6000),
    CAM_HOLD(CAM_TARGET, 42),
    CAM_MOVE_TO(CAM_EYE, 42, -3000, -500, -4500),
    CAM_MOVE_TO(CAM_TARGET, 50, 0, -500, 2500),
    CAM_MOVE_TO(CAM_EYE, 50, -4500, 200, 12500),
    CAM_SET_POS(CAM_TARGET, 0, 1000, 0),
    CAM_SET_POS(CAM_EYE, -30000, -2000, 10000),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -20000, -3000),
    CAM_SET_POS(CAM_EYE, 0, 0, 0),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, -13000, -8000, -15000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_END,
};
MATRIX g_MagicWaveBaseMat = {{{0x400, 0, 0}, {0, 0, -0x800}, {0, 0x400, 0}}, {0, 0, 0x2000}};
MATRIX g_MagicWaveMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
RECT g_MagicWaveRect = {896, 0, 128, 256};
MATRIX* g_MagicPieceWork = (MATRIX*)getScratchAddr(192);
ModelRenderDesc g_MagicGroundDesc = {g_MagicGroundModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicGroundMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
Vahamut2GroundWork* g_MagicGroundWork = (Vahamut2GroundWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmokeSprite = {&g_Vahamut2SmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDustSprite = {&g_Vahamut2DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}, 0, 512};
ModelRenderDesc g_MagicRockDesc = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut2ModelWork* g_MagicRockWork = (Vahamut2ModelWork*)getScratchAddr(0);
SVECTOR* g_MagicRockSpot = (SVECTOR*)getScratchAddr(0);
ModelRenderDesc g_MagicDomeModel = {
    g_Vahamut2DomeModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicDomeMat = {{{0x6800, 0, 0}, {0, 0x6800, 0}, {0, 0, 0x6800}}, {0, -20000, 0}};
Vahamut2ScaleWork* g_MagicDomeWork = (Vahamut2ScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicFlareGlowDesc = {g_Vahamut2FlareGlowModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicFlareCoreDesc = {
    g_Vahamut2FlareGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
s32 g_MagicFlarePage = 0;
TILE g_MagicFlareTiles[2] = {
    {PRIM_LENGTH(3), 0, 64, 128, PRIM_TILE, 80, 0, 160, 166},
    {PRIM_LENGTH(3), 0, 64, 128, PRIM_TILE, 80, 0, 160, 166},
};
Vahamut2ModelWork* g_MagicFlareWork = (Vahamut2ModelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicOverlayModel = {
    g_Vahamut2OverlayModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicOverlayMat = {{{0xF00, 0, 0}, {0, 0, -2000}, {0, 0xF00, 0}}, {0, -296, 0x300}};
ModelRenderDesc g_MagicShaftDesc = {
    g_Vahamut2ShaftModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
Vahamut2ScaleWork* g_MagicShaftWork = (Vahamut2ScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicPlanetDesc = {g_Vahamut2PlanetModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicStarsDesc = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
MATRIX g_MagicStarsMatrix = {{{0x4000, 0, 0}, {0, 0x4000, 0}, {0, 0, 0x4000}}, {0, 5000, 0}};
Vahamut2ModelWork* g_MagicPlanetWork = (Vahamut2ModelWork*)getScratchAddr(0);
TILE g_MagicSkyTiles[2] = {
    {PRIM_LENGTH(3), 0, 32, 128, PRIM_TILE, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 32, 128, PRIM_TILE, 0, 0, 320, 166},
};
// not used
TILE g_MagicUnusedTiles[2] = {
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE, 0, 0, 320, 0},
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE, 0, 0, 320, 0},
};
POLY_G4 g_MagicSkyUpper[2] = {
    {
        PRIM_LENGTH(8), 0, 0, 0, PRIM_POLY_G4 | PRIM_TRANS, 0, 0,
        0, 0, 0, 0, 320, 0,
        255, 255, 255, 0, 0, 0,
        255, 255, 255, 0, 320, 0,
    },
    {
        PRIM_LENGTH(8), 0, 0, 0, PRIM_POLY_G4 | PRIM_TRANS, 0, 0,
        0, 0, 0, 0, 320, 0,
        255, 255, 255, 0, 0, 0,
        255, 255, 255, 0, 320, 0,
    },
};
POLY_G4 g_MagicSkyLower[2] = {
    {
        PRIM_LENGTH(8), 255, 255, 255, PRIM_POLY_G4 | PRIM_TRANS, 0, 0,
        255, 255, 255, 0, 320, 0,
        0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 320, 0,
    },
    {
        PRIM_LENGTH(8), 255, 255, 255, PRIM_POLY_G4 | PRIM_TRANS, 0, 0,
        255, 255, 255, 0, 320, 0,
        0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 320, 0,
    },
};
CVECTOR g_MagicSkyColor = {0, 32, 128, 0};
CVECTOR g_MagicHorizonColor = {255, 255, 255, 0};
s32 g_MagicSkyPage = 0;
SVECTOR g_MagicHorizonPoint = {0, 1428, 9000};
SVECTOR g_MagicSkyTopPoint = {0, -72, 9000};
SVECTOR g_MagicSkyBottomPoint = {0, 2628, 9000};
Vahamut2SkyWork* g_MagicSkyWork = (Vahamut2SkyWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicOrbDesc = {&g_Vahamut2OrbAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
CVECTOR g_MagicOrbBaseColor = {128, 128, 128, SPRITE_POLY_TRANS};
Vahamut2GroundWork* g_MagicOrbWork = (Vahamut2GroundWork*)getScratchAddr(0);
ModelRenderDesc g_MagicBallDesc = {
    g_Vahamut2BallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicTriVerts[3] = {{0, 0, 0}, {-50, 400, 0}, {50, 400, 0}};
Vahamut2RayWork* g_MagicRayWork = (Vahamut2RayWork*)getScratchAddr(0);
ModelRenderDesc g_MagicRingDesc = {g_Vahamut2RingModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut2ScaleWork* g_MagicRingWork = (Vahamut2ScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicBeamDesc = {
    g_Vahamut2BeamModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicBeamShape = {{{-0x500, 0, 0}, {0, 0x500, 0}, {0, 0, 0}}, {0, 0, 0}};
MATRIX* g_MagicBeamWork = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicDebrisDesc = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut2ModelWork* g_MagicDebrisWork = (Vahamut2ModelWork*)getScratchAddr(0);
Vahamut2Tumble* g_MagicTumble = g_Vahamut2Tumbles;
VECTOR* g_MagicDebrisWay = (VECTOR*)getScratchAddr(0);
ModelRenderDesc g_MagicImpactDesc = {
    g_Vahamut2ImpactModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicImpactPos = {-5000, -20000, 0};
ModelRenderDesc g_MagicFallingRockDesc = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut2ModelWork* g_MagicFallingRockWork = (Vahamut2ModelWork*)getScratchAddr(0);
SVECTOR* g_MagicFallWork = (SVECTOR*)getScratchAddr(0);
Vahamut2RayWork* g_MagicFallRayWork = (Vahamut2RayWork*)getScratchAddr(0);
s32 g_MagicTargetsHidden = 0;
SVECTOR g_MagicSummonPos = {0, -10000, -10000};
BattleModel* g_MagicSummonModel = &g_BattleModels[SUMMON];
SVECTOR* g_MagicSummonWork = (SVECTOR*)getScratchAddr(0);
