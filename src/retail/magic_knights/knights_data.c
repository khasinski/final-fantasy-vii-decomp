//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect knights, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/effect_tables.h"
#include "../magic/knights.h"
#include "../magic/knights_attack.h"
#include "../magic/knights_tunnel.h"

#define TILE_SIZE(w, h) ((h) << 16 | (w))
#define TILE_COLOR(code, r, g, b) ((code) << 24 | (b) << 16 | (g) << 8 | (r))
#define PRIM_SPRT 0x64
#define KNIGHT_CAM_ARC_TO(path, frames, ease, bend, x, y, z) (path) | 6, frames, ease, bend, x, y, z
#define KNIGHT_CAM_ATTACH(path, actor, part) (path) | 8, actor, part
#define KNIGHT_CAM_DETACH(path) (path) | 9
#define KNIGHT_CAM_PROJECTION(path, distance) (path) | 10, distance
#define KNIGHT_CAM_RELEASE(path, frames) (path) | 11, frames
typedef struct KnightBeamWork KnightBeamWork; // of knights_arthur.c
typedef struct KnightDebrisWork KnightDebrisWork; // of knights_debris.c
typedef struct KnightModelSparkWork KnightModelSparkWork; // of knights_spark.c
typedef struct KnightModelWork KnightModelWork; // of knights_model.c
typedef struct KnightPillarWork KnightPillarWork; // of knights_pillar.c
typedef struct KnightPortalWork KnightPortalWork; // of knights_portal.c
typedef struct KnightShadowWork KnightShadowWork; // of knights_target.c
typedef struct KnightShardWork KnightShardWork; // of knights_model_prims.c
typedef struct KnightShatterWork KnightShatterWork; // of knights_shatter.c
typedef struct KnightShiftWork KnightShiftWork; // of knights_model_prims.c
typedef struct KnightSparkWork KnightSparkWork; // of knights_03.c
typedef struct KnightTrailWork KnightTrailWork; // of knights_trail.c
typedef struct KnightTunnelWork KnightTunnelWork; // of knights_tunnel.c

extern u_long g_MagicKnightFileA[];
extern u_long g_KnightsKnightFileB[];
extern s32 g_KnightsPillarModel[];
extern s32 g_BattleShadowModel[];
extern SpriteAnim g_KnightsEmberFrames;
extern s32 g_KnightsRingDescAModel[];
extern SpriteAnim g_KnightsSparkleFrames;
extern s32 g_KnightsSpinRingModel[];
extern s32 g_KnightsRingDesc4Model[];
extern s32 g_KnightsRingDesc5Model[];
extern s32 g_MagicPulseHalo[];
extern s32 g_KnightsCastRingModel[];
extern s32 g_KnightsShardModel[];
extern s32 g_KnightsArthurFlashModel[];
extern s32 g_KnightsTunnelAModel[];
extern SVECTOR g_MagicTunnelOffsets[];
extern s32 g_KnightsOutRayModel[];
extern s32 g_KnightsTunnelGlowModel[];
extern s32 g_KnightsTunnelCoreBModel[];
extern s32 g_MagicPulseBall[];
extern s32 g_KnightsShardRenderModel[]; // g_MagicShardModel of the code

u_long* g_MagicKnightFiles[2] = {g_MagicKnightFileA, g_KnightsKnightFileB};
SVECTOR g_MagicKnightPlaceRot = {0, 0, 0};
MATRIX g_MagicCasterPlace = {0};
// The bone that holds the sword of each knight
s16 g_MagicKnightSwordBones[KNIGHTS] = {33, 47, 30, 43, 33, 43, 30, 47, 30, 47, 43, 33, 48};
// The bits of KnightModel.param, the colour of the trail
s32 g_MagicKnightParams[KNIGHTS] = {
    0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080,
    0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080, 0x00FFC080,
};
// Where each knight stands, given as a view of the scene
KnightView g_MagicKnightViews[KNIGHTS] = {
    {{0, 0, 0}, {-11000, -3000, -2000}},
    {{0, 1000, 0}, {6000, 8000, -6000}},
    {{1000, 0, 500}, {12000, -15000, -3000}},
    {{0, 500, 1100}, {12000, -5500, -1900}},
    {{-2000, 0, 0}, {-2000, 0, -10000}},
    {{0, 0, 0}, {-5000, 5000, 10000}},
    {{0, 0, 0}, {-5000, -15000, 10000}},
    {{0, 0, 0}, {7000, -7000, -7000}},
    {{0, 0, 0}, {0, -20000, 1000}},
    {{0, 0, 0}, {0, -10000, 1000}},
    {{0, 0, 0}, {0, 0, 10000}},
    {{0, -2000, 2000}, {0, -10000, 12000}},
    {{0, 0, 4096}, {0, 0, 0}},
};
MATRIX g_MagicSpriteMatrix = {0};
SVECTOR* g_MagicScrollCorners = (SVECTOR*)getScratchAddr(192);
KnightShardWork* g_MagicShardWork = (KnightShardWork*)getScratchAddr(192);
KnightShiftWork* g_MagicShiftWork = (KnightShiftWork*)getScratchAddr(192);
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 0, 0};
POLY_FT4 g_MagicBgPoly = {PRIM_LENGTH(9), 128, 128, 128, PRIM_POLY_FT4 | PRIM_TRANS, 0, 0, 127, 243, 0, 0, 0, 127, 243,
    TPAGE(2, 1, 0, 256), 0, 0, 127, 243, 0, 0, 0, 127, 243, 0};
s16 g_MagicKnightsCamera[] = {
    KNIGHT_CAM_RELEASE(CAM_TARGET, 4), KNIGHT_CAM_RELEASE(CAM_EYE, 4), CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -5000), CAM_HOLD(CAM_TARGET, 50), CAM_HOLD(CAM_EYE, 50),
    KNIGHT_CAM_PROJECTION(0, 256), CAM_SET_POS(CAM_TARGET, 0, 0, 0), CAM_SET_POS(CAM_EYE, 0, -20000, -1000),
    CAM_EASE_TO(CAM_TARGET, 30, -0x1FF, 0, 5000, 0), CAM_EASE_TO(CAM_EYE, 30, -0x1FF, 0, 0, -250),
    KNIGHT_CAM_PROJECTION(0, 512), CAM_SET_POS(CAM_TARGET, 0, 5000, 0), CAM_SET_POS(CAM_EYE, 0, 5000, 10000),
    CAM_MOVE_TO(CAM_TARGET, 25, 0, 0, 0), CAM_DOLLY_TO(CAM_EYE, 25, -11000, -3000, -2000), CAM_HOLD(CAM_TARGET, 5),
    CAM_HOLD(CAM_EYE, 5), CAM_HOLD(CAM_TARGET, 5), CAM_HOLD(CAM_EYE, 5), CAM_HOLD(CAM_TARGET, 49),
    CAM_HOLD(CAM_EYE, 49), CAM_MOVE_TO(CAM_TARGET, 32, 0, 1000, 0), CAM_DOLLY_TO(CAM_EYE, 32, 6000, 8000, -6000),
    CAM_HOLD(CAM_TARGET, 32), CAM_HOLD(CAM_EYE, 32), CAM_MOVE_TO(CAM_TARGET, 8, 1000, 0, 500),
    CAM_DOLLY_TO(CAM_EYE, 8, 12000, -15000, -3000), CAM_HOLD(CAM_TARGET, 41), CAM_HOLD(CAM_EYE, 41),
    CAM_MOVE_TO(CAM_TARGET, 14, 0, 1000, 1000), CAM_DOLLY_TO(CAM_EYE, 14, 12000, -5500, -1900),
    CAM_HOLD(CAM_TARGET, 10), CAM_HOLD(CAM_EYE, 10), CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, 4500, -2000), CAM_HOLD(CAM_TARGET, 40), CAM_HOLD(CAM_EYE, 40),
    CAM_MOVE_TO(CAM_TARGET, 20, 0, 0, 0), CAM_DOLLY_TO(CAM_EYE, 20, -2000, 0, -10000), CAM_HOLD(CAM_TARGET, 6),
    KNIGHT_CAM_ARC_TO(CAM_EYE, 6, 0, 1024, -4000, 0, 12000), CAM_HOLD(CAM_TARGET, 15), CAM_HOLD(CAM_EYE, 15),
    CAM_MOVE_TO(CAM_TARGET, 5, 0, 0, 0), CAM_DOLLY_TO(CAM_EYE, 5, -5000, 5000, 10000), CAM_HOLD(CAM_TARGET, 27),
    CAM_HOLD(CAM_EYE, 27), CAM_MOVE_TO(CAM_TARGET, 16, 0, 0, 1000), CAM_DOLLY_TO(CAM_EYE, 16, -4000, -15000, 10000),
    CAM_HOLD(CAM_TARGET, 58), CAM_HOLD(CAM_EYE, 58), CAM_HOLD(CAM_TARGET, 7), CAM_HOLD(CAM_EYE, 7),
    CAM_HOLD(CAM_TARGET, 36), CAM_HOLD(CAM_EYE, 36), CAM_MOVE_TO(CAM_TARGET, 8, 0, 0, 1000),
    CAM_DOLLY_TO(CAM_EYE, 8, 3000, -20000, 5000), CAM_HOLD(CAM_TARGET, 38), CAM_HOLD(CAM_EYE, 38),
    KNIGHT_CAM_ATTACH(CAM_TARGET, 0, 3), KNIGHT_CAM_ATTACH(CAM_EYE, 0, 3), CAM_SET_POS(CAM_TARGET, 0, 700, 0),
    CAM_SET_POS(CAM_EYE, -5000, 700, 0), CAM_HOLD(CAM_TARGET, 30), CAM_HOLD(CAM_EYE, 30),
    KNIGHT_CAM_DETACH(CAM_TARGET), KNIGHT_CAM_DETACH(CAM_EYE), CAM_SET_POS(CAM_TARGET, 0, 0, 1000),
    CAM_SET_POS(CAM_EYE, 3000, -20000, 5000), CAM_HOLD(CAM_TARGET, 40), CAM_HOLD(CAM_EYE, 40),
    CAM_MOVE_TO(CAM_TARGET, 29, 0, -1000, 1000), CAM_DOLLY_TO(CAM_EYE, 29, -7000, -10000, 12000),
    KNIGHT_CAM_ATTACH(CAM_TARGET, 1, 3), KNIGHT_CAM_ATTACH(CAM_EYE, 1, 3), CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, 5000, 0, 0), CAM_HOLD(CAM_TARGET, 10), CAM_HOLD(CAM_EYE, 10), KNIGHT_CAM_DETACH(CAM_TARGET),
    KNIGHT_CAM_DETACH(CAM_EYE), CAM_EASE_TO(CAM_TARGET, 37, 0x2FF, 0, 0, 1000),
    CAM_EASE_TO(CAM_EYE, 37, 0x2FF, 0, -15000, 3000), CAM_MOVE_TO(CAM_TARGET, 10, 0, -1000, 0),
    CAM_DOLLY_TO(CAM_EYE, 10, 0, -1000, 5000), CAM_HOLD(CAM_TARGET, 10), CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 41, 0, 0, 0), CAM_MOVE_TO(CAM_EYE, 41, 0, 2000, 10000),
    CAM_MOVE_TO(CAM_TARGET, 11, -500, -2000, 2000), CAM_DOLLY_TO(CAM_EYE, 11, 0, -10000, 12000),
    CAM_HOLD(CAM_TARGET, 15), CAM_HOLD(CAM_EYE, 15), KNIGHT_CAM_ATTACH(CAM_TARGET, 1, 3),
    KNIGHT_CAM_ATTACH(CAM_EYE, 1, 3), CAM_SET_POS(CAM_TARGET, 0, 0, 0), CAM_SET_POS(CAM_EYE, 5000, 0, 0),
    CAM_HOLD(CAM_TARGET, 10), CAM_HOLD(CAM_EYE, 10), KNIGHT_CAM_DETACH(CAM_TARGET), KNIGHT_CAM_DETACH(CAM_EYE),
    CAM_SET_POS(CAM_TARGET, 0, 1000, 0), CAM_SET_POS(CAM_EYE, 8000, 8000, -7000), CAM_HOLD(CAM_TARGET, 25),
    CAM_HOLD(CAM_EYE, 25), CAM_MOVE_TO(CAM_TARGET, 45, 0, 0, 0), CAM_MOVE_TO(CAM_EYE, 45, 0, -20000, 5000),
    CAM_HOLD(CAM_TARGET, 50), CAM_HOLD(CAM_EYE, 50), KNIGHT_CAM_ATTACH(CAM_TARGET, 0, -1),
    KNIGHT_CAM_ATTACH(CAM_EYE, 0, -1), CAM_SET_POS(CAM_TARGET, 0, -2200, 0), CAM_SET_POS(CAM_EYE, 0, -2200, 1000),
    CAM_HOLD(CAM_TARGET, 16), CAM_MOVE_TO(CAM_EYE, 16, 0, -2200, 5000), KNIGHT_CAM_DETACH(CAM_TARGET),
    KNIGHT_CAM_DETACH(CAM_EYE), CAM_EASE_TO(CAM_TARGET, 54, 0x2FF, 0, -2500, -5000),
    CAM_EASE_TO(CAM_EYE, 54, 0x2FF, 0, 4000, 15000), CAM_HOLD(CAM_TARGET, 10), CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, 0, 0), CAM_MOVE_TO(CAM_EYE, 10, 0, -500, 8000), CAM_HOLD(CAM_TARGET, 5),
    CAM_HOLD(CAM_EYE, 5), CAM_EASE_TO(CAM_TARGET, 30, 0x2E0, 0, -2500, 0), CAM_HOLD(CAM_EYE, 30),
    CAM_HOLD(CAM_TARGET, 45), CAM_HOLD(CAM_EYE, 45), CAM_END,
};
KnightPortalMesh* g_MagicPortalMesh = (KnightPortalMesh*)g_MagicKnightFileA; // until the second file is loaded
MATRIX g_MagicWaveBaseMat = {{{0x400, 0, 0}, {0, 0, -0x400}, {0, 0x400, 0}}, {0, 0, 0x1800}};
MATRIX g_MagicWaveMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
RECT g_MagicWaveRect = {832, 0, 196, 196};
s32 g_MagicPortalPage = 0;
KnightPortalWork* g_MagicPortalWork = (KnightPortalWork*)getScratchAddr(0);
ModelRenderDesc g_MagicPillar = {
    g_KnightsPillarModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicPillarScale = {{{12114, 0, 0}, {0, 12114, 0}, {0, 0, 12114}}, {0, 0, 0}};
KnightPillarWork* g_MagicPillarWork = (KnightPillarWork*)getScratchAddr(0);
KnightDebrisWork* g_MagicDebrisWork = (KnightDebrisWork*)getScratchAddr(0);
s32 g_MagicDebrisAmount = 0;
ModelRenderDesc g_MagicShadow = {g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0};
KnightShadowWork* g_MagicShadowWork = (KnightShadowWork*)getScratchAddr(0);
SVECTOR g_MagicSparkLine[3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
KnightModelSparkWork* g_MagicSparkWork = (KnightModelSparkWork*)getScratchAddr(0);
MATRIX g_MagicIdentity = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
KnightTrailWork* g_MagicTrailWork = (KnightTrailWork*)getScratchAddr(0);
ModelRenderDesc g_MagicKnightRender = {0, MODEL_DEPTH_CUE, 0, 0x800, TPAGE(0, 1, 0, 0), 0};
KnightModelWork* g_MagicKnightWork = (KnightModelWork*)getScratchAddr(0);
s32 g_MagicKnightCount = 0;
s32 g_MagicTargetCursor = 0;
SpriteRenderDesc g_MagicEmber = {&g_KnightsEmberFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicRingRender = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightRingWork* g_MagicRingWork = (KnightRingWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDescA = {g_KnightsRingDescAModel, 10, 0, 4096, 672, 2048, 928, 8192, 767, {0, 0, 0}, -1};
KnightTrailDesc g_MagicFirstTrail = {{{0, 0, -2000}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightOrbitWork* g_MagicOrbitWork = (KnightOrbitWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDescB = {g_KnightsRingDescAModel, 20, 0, 4096, 672, 2048, 928, 8192, 767, {0, 0, 0}, -1};
KnightTrailDesc g_MagicTrail2A = {{{0, 0, -2554}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail2B = {{{0, 0, 0}, {0, 0, 2180}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTurnWork* g_MagicKnight2Work = (KnightTurnWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSparkle = {&g_KnightsSparkleFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicSpinRing = {g_KnightsSpinRingModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightRingWork* g_MagicSpinRingWork = (KnightRingWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicStar = {&g_KnightsSparkleFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
KnightOrbitWork* g_MagicStarWork = (KnightOrbitWork*)getScratchAddr(0);
SVECTOR g_MagicSpinRingPos[4] = {{0, 0, 0}, {1000, 2000, 0}, {0, 2000, -500}, {0, -1000, 1000}};
KnightSparkWork* g_MagicHandSparkWork = (KnightSparkWork*)getScratchAddr(0);
KnightTrailDesc g_MagicTrail3A = {{{0, 0, -1476}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail3B = {{{0, 0, 0}, {0, 0, 1517}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTurnWork* g_MagicKnight3Work = (KnightTurnWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc4 = {g_KnightsRingDesc4Model, 12, 0, 4096, 672, 2048, 928, 0, 0, {0, 0, 1024}, -1};
KnightTrailDesc g_MagicTrail4 = {{{0, 0, -2129}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTurnWork* g_MagicKnight4Work = (KnightTurnWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc5 = {g_KnightsRingDesc5Model, 10, 0, 4096, 672, 2048, 928, 8192, 767, {0, 0, 512}, -1};
KnightTrailDesc g_MagicTrail5 = {{{0, 0, -2709}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
// not used
void* g_MagicUnusedWork = (void*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc6A = {g_KnightsRingDesc4Model, 10, 0, 4096, 767, 2048, 928, 0, 0, {0, 0, 512}, -1};
KnightRingDesc g_MagicRingDesc6B = {g_KnightsRingDesc4Model, 10, 0, 4096, 767, 2048, 928, 0, 0, {0, 0, 1536}, -1};
KnightTrailDesc g_MagicTrail6 = {{{0, 0, -2007}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTurnWork* g_MagicKnight6Work = (KnightTurnWork*)getScratchAddr(0);
ModelRenderDesc g_MagicCastFlash = {
    g_MagicPulseHalo, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicCastFlashPos = {0, 0, 0};
ModelRenderDesc g_MagicCastRing = {g_KnightsCastRingModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightScaleWork* g_MagicCastRingWork = (KnightScaleWork*)getScratchAddr(0);
SVECTOR g_MagicKnight7Orbit = {0x500, -0x400, -128};
KnightTrailDesc g_MagicTrail7A = {{{0, 0, -591}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail7B = {{{0, 0, 0}, {0, 0, 567}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightOrbitWork* g_MagicKnight7Work = (KnightOrbitWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc8 = {g_KnightsRingDescAModel, 10, 0, 4096, 0, 2048, 928, 8192, 767, {0, 0, 0}, -1};
KnightTrailDesc g_MagicTrail8A = {{{0, 0, -2376}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail8B = {{{0, 0, 0}, {0, 0, 2296}}, {0x80, 0xC0, 0xFF, 0x00}};
SVECTOR g_MagicKnight8Path = {0, 0, 0};
KnightOrbitWork* g_MagicKnight8Work = (KnightOrbitWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShard = {g_KnightsShardModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightOrbitWork* g_MagicFlyingShardWork = (KnightOrbitWork*)getScratchAddr(0);
SVECTOR g_MagicShardFrom = {0, -3000, 2000};
SVECTOR g_MagicShardTo = {0, 0, 0};
SVECTOR* g_MagicShardVec = (SVECTOR*)getScratchAddr(0);
ModelRenderDesc g_MagicBurst = {
    g_MagicPulseHalo, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicKnight9Orbit = {0, -0x400, 0};
KnightTrailDesc g_MagicTrail9A = {{{0, 0, -1401}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail9B = {{{0, 0, 0}, {0, 0, 1426}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightOrbitWork* g_MagicKnight9Work = (KnightOrbitWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc10 = {g_KnightsRingDesc5Model, 10, 0, 4096, 767, 2048, 416, 0, 767, {0, 0, 0}, -1};
SVECTOR g_MagicKnight10Orbit = {0, -0x400, -64};
KnightTrailDesc g_MagicTrail10A = {{{0, 0, -2270}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightTrailDesc g_MagicTrail10B = {{{0, 0, 0}, {0, 0, 2364}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightOrbitWork* g_MagicKnight10Work = (KnightOrbitWork*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc11A = {g_KnightsRingDesc5Model, 10, 0, 4096, 767, 2048, 0, 4096, 767, {0, 0, 0}, -1};
KnightRingDesc g_MagicRingDesc11B = {g_KnightsRingDesc5Model, 10, 0, 4096, 767, 2048, 0, 4096, 767, {0, 0, 1024}, -1};
KnightRingDesc g_MagicRingDesc11C = {g_KnightsRingDesc4Model, 10, 0, 8192, 767, 2048, 928, 4096, 767, {0, 0, 0}, -1};
SVECTOR g_MagicRingPos11C = {0, -500, 0};
KnightTrailDesc g_MagicTrail11 = {{{0, 0, -1952}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
SVECTOR* g_MagicKnight11Pos = (SVECTOR*)getScratchAddr(0);
KnightRingDesc g_MagicRingDesc12A = {g_KnightsRingDesc5Model, 10, 0, 4096, 767, 2048, 928, 4096, 767, {0, 0, 512}, -1};
KnightRingDesc g_MagicRingDesc12B = {g_KnightsRingDesc5Model, 10, 0, 4096, 767, 2048, 928, 4096, 767, {0, 0, 1536}, -1};
SVECTOR g_MagicKnight12Orbit = {-0x200, 0x300, 0x700};
KnightTrailDesc g_MagicTrail12 = {{{0, 0, -1818}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
KnightOrbitWork* g_MagicKnight12Work = (KnightOrbitWork*)getScratchAddr(0);
ModelRenderDesc g_MagicArthurFlash = {
    g_KnightsArthurFlashModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicArthurFlashScale = {{{0x100, 0, 0}, {0, 0x100, 0}, {0, 0, 0x100}}, {0, -120, 0x200}};
KnightRingDesc g_MagicArthurRing = {g_KnightsRingDesc4Model, 12, 0, 8192, 672, 2048, 928, 0, 0, {0, 0, 1024}};
ModelRenderDesc g_MagicArthurBeam = {
    g_MagicPulseHalo, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicArthurBeamPosA = {-150, -4300, -5000};
SVECTOR g_MagicArthurBeamPosB = {150, -4300, -5000};
MATRIX g_MagicArthurBeamScale = {0};
KnightBeamWork* g_MagicArthurBeamWork = (KnightBeamWork*)getScratchAddr(0);
KnightTrailDesc g_MagicArthurTrail = {{{0, 0, -6160}, {0, 0, 0}}, {0x80, 0xC0, 0xFF, 0x00}};
MATRIX g_MagicTunnelPlace = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
KnightShiftDesc g_MagicTunnelA = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 4096, TPAGE(0, 1, 0, 0),
    0, g_MagicTunnelOffsets};
KnightShiftDesc g_MagicTunnelB = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 128, 4096, TPAGE(0, 1, 0,
    0), 0, g_MagicTunnelOffsets};
KnightShiftDesc g_MagicTunnelC = {g_KnightsTunnelAModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 4096, TPAGE(0, 1, 0, 0),
    0, g_MagicTunnelOffsets};
KnightTunnelWork* g_MagicTunnelWork = (KnightTunnelWork*)getScratchAddr(0);
ModelRenderDesc g_MagicOutRay = {
    g_KnightsOutRayModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightSpinWork* g_MagicOutRayWork = (KnightSpinWork*)getScratchAddr(0);
s32 g_MagicOutRayAccum = 0;
ModelRenderDesc g_MagicInRay = {
    g_KnightsOutRayModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightSpinWork* g_MagicInRayWork = (KnightSpinWork*)getScratchAddr(0);
s32 g_MagicInRayAccum = 0;
KnightTile g_MagicMistTile = {0, 0, 0, 0, 0, 0, TILE_SIZE(256, 256), TILE_COLOR(PRIM_SPRT, 128, 128, 128), TPAGE(0, 1,
    768, 0), getClut(128, 480)};
s32 g_MagicMistScroll = 0;
ModelRenderDesc g_MagicTunnelGlow = {
    g_KnightsTunnelGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightScaleWork* g_MagicTunnelGlowWork = (KnightScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicTunnelCoreA = {
    g_KnightsTunnelGlowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicTunnelCoreB = {
    g_KnightsTunnelCoreBModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
KnightScaleWork* g_MagicTunnelCoreWork = (KnightScaleWork*)getScratchAddr(0);
ModelRenderDesc g_MagicPulse = {g_MagicPulseBall, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
KnightSpinWork* g_MagicPulseWork = (KnightSpinWork*)getScratchAddr(0);
KnightTunnel g_MagicTunnelsA[2] = {
    {{0x80, 0x40, 0x40, 0x00}, {1024, 0, 0}, {0, 0, 4}, {2048, 2048, 1024}, 84, 32, 27, 60, -2462, 2, 2, 0},
    {{0xFF, 0x00, 0x00, 0x00}, {1024, 0, 0}, {0, 0, 16}, {2048, 2048, 1024}, 84, 32, 27, 20, -2462, 2, 0, 1231},
};
KnightTunnel g_MagicTunnelsB[2] = {
    {{0x00, 0x00, 0xFF, 0x00}, {0, 1024, 0}, {0, 0, 4}, {2048, 2048, 1024}, 27, 78, 30, 20, -2462, 2, 0, 0},
    {{0x80, 0x00, 0x80, 0x00}, {0, 1024, 0}, {0, 0, 8}, {2048, 2048, 1024}, 27, 78, 30, 60, -2462, 2, 0, 1231},
};
KnightTunnel g_MagicTunnelRays = {{0x00, 0x40, 0x80, 0x00}, {0, 0, 0}, {0, 0, 4}, {2048, 2048, 2048}, 30, 56, 37, 25,
    -1231, 2, 1, 0};
KnightTunnel g_MagicTunnelMist = {{0x00, 0x80, 0x00, 0x00}, {0, 2048, 0}, {0, 0, 4}, {2048, 2048, 2048}, 37, 34, 36, 60,
    -3693, 2, 0, 0};
// not used
KnightTunnel g_MagicUnusedTunnel = {{0xF0, 0xF0, 0x00, 0x00}, {1024, 0, 0}, {0, 0, 8}, {2048, 2048, 2048}, 37, 71, 36,
    20, -2462, 2, 1, 1231};
KnightTunnel g_MagicTunnelPulse = {{0xF0, 0x80, 0x00, 0x00}, {0, 2048, 0}, {0, 0, -24}, {2048, 2048, 2048}, 36, 192, 51,
    0, -3693, 3, 0, 0};
KnightTunnelCore g_MagicCorePulse = {{0, 0, 0}, {32, 16, 5}, 36, 254, 75, 0};
KnightTunnelCore g_MagicCoreLast = {{0, 0, 0}, {136, 68, 17}, 108, 198, 15, 1};
KnightShardWork* g_MagicShardWaveWork = (KnightShardWork*)getScratchAddr(192);
KnightShardWork* g_MagicShardFlyWork = (KnightShardWork*)getScratchAddr(192);
ModelRenderDesc g_MagicShardRender = {g_KnightsShardRenderModel, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32 g_MagicShardPage = 0;
TILE g_MagicShardTiles[2] = {
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 255, 255, 255, PRIM_TILE | PRIM_TRANS, 0, 0, 320, 166},
};
KnightShatterWork* g_MagicShatterWork = (KnightShatterWork*)getScratchAddr(0);
