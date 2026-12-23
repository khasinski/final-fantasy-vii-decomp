//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect vahamut0, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/effect_tables.h"
#include "../magic/vahamut0.h"

#define TILE_SIZE(w, h) ((h) << 16 | (w))
#define TILE_COLOR(code, r, g, b) ((code) << 24 | (b) << 16 | (g) << 8 | (r))
#define PRIM_SPRT 0x64

typedef struct Vahamut0WaveWork Vahamut0WaveWork; // of vahamut0_wave_sim.c

extern s32 g_Vahamut0CloudAModel[];
extern s32 g_Vahamut0CloudBModel[];
extern s32 g_Vahamut0SkyModel[];
extern s32 g_Vahamut0PlanetAModel[];
extern s32 g_Vahamut0PlanetBModel[];
extern SpriteAnim g_Vahamut0LensFlareAnim0;
extern SpriteAnim g_Vahamut0LensFlareAnim1;
extern SpriteAnim g_Vahamut0LensFlareAnim2;
extern SpriteAnim g_Vahamut0LensFlareAnim3;
extern s32 g_Vahamut0BeamModel[];
extern s32 g_Vahamut0FlareModel[];
extern s32 g_Vahamut0RingModel[];
extern s32 g_Vahamut0GlowModel[];
extern s32 g_Vahamut0ShaftModel[];
extern s32 g_Vahamut0TipModel[];
extern s32 g_Vahamut0BallModel[];
extern s32 g_Vahamut0ShockModel[];
extern s32 g_Vahamut0ShockGlowModel[];
extern SpriteAnim g_Vahamut0SmokeAnim;

Vahamut0SpriteWork* g_MagicSpriteWork = (Vahamut0SpriteWork*)getScratchAddr(192);
ModelRenderDesc g_MagicCloudAModel = {g_Vahamut0CloudAModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicCloudBModel = {
    g_Vahamut0CloudBModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
VECTOR g_MagicCloudAScale = {0x3000, 0x3000, 0x3000};
VECTOR g_MagicCloudBScale = {0x3000, 0x3000, 0x3000};
Vahamut0ModelWork* g_MagicCloudWork = (Vahamut0ModelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicSkyModel = {g_Vahamut0SkyModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicSkyMat = {{{0x800, 0, 0}, {0, 0x800, 0}, {0, 0, 0x800}}, {0, 0, 15000}};
VECTOR g_MagicSkyScale = {0xE00, 0xE00, 0xE00};
MATRIX* g_MagicSkyWork = (MATRIX*)getScratchAddr(0);
MagicTileDesc g_MagicStarTile = {0, 0, 0, 0, 0, 0, TILE_SIZE(256, 256), TILE_COLOR(PRIM_SPRT, 128, 128, 128), TPAGE(0,
    1, 640, 256), getClut(128, 482)};
MagicTileDesc g_MagicNebulaTiles[3] = {
    {0, 0, 0, 0, 32, 0, TILE_SIZE(96, 96), TILE_COLOR(PRIM_SPRT | PRIM_TRANS, 128, 128, 128), TPAGE(1, 1, 704, 256),
        getClut(768, 254)},
    {0, 0, 0, 0, 128, 0, TILE_SIZE(128, 128), TILE_COLOR(PRIM_SPRT | PRIM_TRANS, 128, 128, 128), TPAGE(1, 1, 704, 256),
        getClut(768, 253)},
    {0, 0, 0, 0, 0, 0, TILE_SIZE(64, 64), TILE_COLOR(PRIM_SPRT | PRIM_TRANS, 128, 128, 128), TPAGE(1, 1, 768, 256),
        getClut(768, 252)},
};
DVECTOR g_MagicNebulaPos[3] = {{200, 900}, {800, 500}, {500, 100}};
Vahamut0StarWork* g_MagicStarWork = (Vahamut0StarWork*)getScratchAddr(0);
ModelRenderDesc g_MagicPlanetAModel = {
    g_Vahamut0PlanetAModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPlanetAPos = {0, 0, 0};
ModelRenderDesc g_MagicPlanetBModel = {
    g_Vahamut0PlanetBModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPlanetBPos = {0, 0, 0};
Vahamut0LensFlare g_MagicLensFlares[5] = {{1, 2000}, {2, 1500}, {4, 1000}, {3, 500}, {4, 200}};
SpriteRenderDesc g_MagicLensFlareSprite = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
CVECTOR g_MagicLensFlareColor = {128, 128, 128, 46};
SpriteAnim* g_MagicLensFlareAnims[4] = {
    &g_Vahamut0LensFlareAnim0,
    &g_Vahamut0LensFlareAnim1,
    &g_Vahamut0LensFlareAnim2,
    &g_Vahamut0LensFlareAnim3,
};
SVECTOR g_MagicLensFlarePos = {0, 0, 0};
MATRIX* g_MagicLensFlareWork = (MATRIX*)getScratchAddr(0);
s32 g_MagicPlanetStage = 0;
ModelRenderDesc g_MagicBeamModel = {
    g_Vahamut0BeamModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
Vahamut0ModelWork* g_MagicBeamWork = (Vahamut0ModelWork*)getScratchAddr(0);
// not used
void* g_MagicUnusedWork = (void*)getScratchAddr(0);
ModelRenderDesc g_MagicFlareModel = {
    g_Vahamut0FlareModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicFlarePos = {0, -10000, -10000};
ModelRenderDesc g_MagicRingModel = {
    g_Vahamut0RingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicRingMat = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 150, -750}};
MATRIX* g_MagicRingWork = (MATRIX*)getScratchAddr(0);
s32 g_MagicRingAccum = 0;
ModelRenderDesc g_MagicGlowModel = {
    g_Vahamut0GlowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicGlowMat = {0};
SVECTOR g_MagicGlowPos = {0, 150, -750};
SVECTOR g_MagicTriVerts[3] = {{0, 0, 0}, {-50, 400, 0}, {50, 400, 0}};
Vahamut0SparkWork* g_MagicSparkWork = (Vahamut0SparkWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShaftModel = {
    g_Vahamut0ShaftModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicTipModel = {
    g_Vahamut0TipModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicBallModel = {
    g_Vahamut0BallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicShaftEndMat = {{{0x200, 0, 0}, {0, 0x200, 0}, {0, 0, 0x200}}, {0, 0, 0}};
SVECTOR g_MagicShaftRot = {0x200, 0x800, 0x200};
SVECTOR g_MagicMouthRot = {0, 0, 0};
Vahamut0ShaftWork* g_MagicShaftWork = (Vahamut0ShaftWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShockModel = {
    g_Vahamut0ShockModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicShockRot = {-0x200, 0x800, 0};
Vahamut0ModelWork* g_MagicShockWork = (Vahamut0ModelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShockGlowModel = {
    g_Vahamut0ShockGlowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicShockGlowRot = {-0x200, 0x800, 0};
Vahamut0ModelWork* g_MagicShockGlowWork = (Vahamut0ModelWork*)getScratchAddr(0);
TILE g_MagicBgTiles[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
};
s32 g_MagicBgFlip = 0;
ModelRenderDesc g_MagicFaceModelA = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicFaceModelB = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicFaceRotA = {0x400, 0x400, 0x400};
SVECTOR g_MagicFaceRotB = {0x400, 0x400, 0x400};
MATRIX g_MagicFaceMatA = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {-40, -0x100, 0x1000}};
MATRIX g_MagicFaceMatB = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {-40, -0x100, 0x1000}};
VECTOR* g_MagicFaceScale = (VECTOR*)getScratchAddr(0);
ModelRenderDesc g_MagicGleamModel = {0, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut0GleamWork* g_MagicGleamWork = (Vahamut0GleamWork*)getScratchAddr(0);
ModelRenderDesc g_MagicVahamut0GlobeDesc = {
    g_Vahamut0BallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicVahamut0GlobeMat = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, -296, 0x1000}};
// not used
void* g_MagicUnusedWork2 = (void*)getScratchAddr(0);
CVECTOR g_MagicVahamut0WaveBaseColor = {128, 128, 128, 62};
s32 g_MagicVahamut0WaveBuffer = 0;
// not used
CVECTOR g_MagicUnusedColor = {128, 128, 128, 0};
Vahamut0WaveWork* g_MagicVahamut0WaveWork = (Vahamut0WaveWork*)getScratchAddr(0);
ModelRenderDesc g_MagicHitFlashModel = {
    g_Vahamut0BallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicHitFlashPos = {0, 0, 0};
ModelRenderDesc g_MagicDomeModel = {0, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
Vahamut0ModelWork* g_MagicDomeWork = (Vahamut0ModelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicWaveRingModel = {
    0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
Vahamut0ModelWork* g_MagicWaveRingWork = (Vahamut0ModelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicRayModel = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicRayMat = {0};
MATRIX* g_MagicRayWork = (MATRIX*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmokeSprite = {&g_Vahamut0SmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicColumnModel = {
    0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicColumnCoreModel = {
    g_Vahamut0BallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicColumnMat = {{{0x7000, 0, 0}, {0, 0x4000, 0}, {0, 0, 0x7000}}, {0, 0, 0}};
MATRIX g_MagicColumnCoreMat = {{{0x200, 0, 0}, {0, 0x200, 0}, {0, 0, 0x200}}, {0, 0, 0}};
Vahamut0ColumnWork* g_MagicColumnWork = (Vahamut0ColumnWork*)getScratchAddr(0);
Vahamut0TurnWork* g_MagicTurnWork = (Vahamut0TurnWork*)getScratchAddr(0);
// not used
void* g_MagicUnusedWork3 = (void*)getScratchAddr(0);
SVECTOR g_MagicSummonPos = {-2240, -5000, 360};
Vahamut0TurnWork* g_MagicSummonWork = (Vahamut0TurnWork*)getScratchAddr(0);
