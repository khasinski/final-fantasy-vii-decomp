//! PSYQ=3.3 CC1=2.6.3
// Tables of the effect alex between its code, pictures and models.
#include "../magic/effect_data.h"
#include "../magic/alex.h"
#include "../magic/effect_prims.h"

typedef struct AlexBeamWork AlexBeamWork; // of alex_beams.c
typedef struct AlexFireWork AlexFireWork; // of alex_beams.c
typedef struct AlexJetWork AlexJetWork; // of alex_jets.c
typedef struct AlexSweepWork AlexSweepWork; // of alex_beams.c

extern SVECTOR g_AlexPitVertices1[];
extern SVECTOR g_AlexPitVertices2[];
extern SVECTOR g_AlexPitVertices3[];
extern SVECTOR g_AlexPitVertices4[];
extern SVECTOR g_AlexPitVertices5[];
extern SVECTOR g_AlexPitVertices6[];
extern SVECTOR g_AlexPitVertices7[];
extern SVECTOR g_AlexPitVertices8[];
extern SVECTOR g_AlexPitVertices9[];
extern SVECTOR g_AlexPitVertices10[];
extern SpriteAnim g_MagicSmokeAnim;
extern s32 g_AlexDebrisModel1[];
extern s32 g_AlexDebrisModel2[];
extern s32 g_AlexDebrisModel3[];
extern s32 g_AlexBallModel[];

MATRIX g_MagicSpriteMatrix = {0};
MATRIX g_MagicWaveBaseMat = {{{0, 0, -0x600}, {-0x800, 0, 0}, {0, 0x800, 0}}, {-563, 0, 0x3000}};
MATRIX g_MagicWaveMat = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
RECT g_MagicWaveRect = {832, 0, 192, 256};
ModelRenderDesc g_MagicPitModelDesc = {(s32*)&g_MagicPitModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicPitMatrix = {{{0, 0, 0x1000}, {0, 0x1000, 0}, {-0x1000, 0, 0}}, {0, 0, -1500}};
SVECTOR* g_MagicPitPoses[PIT_POSES] = {
    g_AlexPitVertices1, g_AlexPitVertices2, g_AlexPitVertices3, g_AlexPitVertices4, g_AlexPitVertices5,
    g_AlexPitVertices6, g_AlexPitVertices7, g_AlexPitVertices8, g_AlexPitVertices9, g_AlexPitVertices10,
};
s32 g_MagicPitPage = 0;
// not used: MagicDrawPit has the corners of the cover in its code
SVECTOR g_MagicPitCorners[4] = {{-5433, 0, -5860}, {5924, 0, -5860}, {-5433, 0, 6052}, {5924, 0, 6052}};
POLY_F4 g_MagicPitCover[2][4] = {
    {
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
    },
    {
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
        {PRIM_LENGTH(5), 0, 0, 0, PRIM_POLY_F4, 0, 0, 0, 0, 0, 0, 0, 0},
    },
};
AlexPitWork* g_MagicPitWork = (AlexPitWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmokeDesc = {&g_MagicSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
// not used
void* g_MagicUnusedWork1 = (void*)getScratchAddr(0);
ModelRenderDesc g_MagicDebrisModelDesc = {0, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicDebrisModels[3] = {g_AlexDebrisModel1, g_AlexDebrisModel2, g_AlexDebrisModel3};
AlexModelWork* g_MagicDebrisWork = (AlexModelWork*)getScratchAddr(0);
// not used
void* g_MagicUnusedWork2 = (void*)getScratchAddr(0);
SpriteRenderDesc g_MagicSmokeDesc2 = {&g_MagicSmokeAnim, {64, 64, 128, SPRITE_POLY_TRANS}, 0, 64};
SVECTOR g_MagicMouthPos = {0, -4200, 2500};
AlexJetWork* g_MagicJetWork = (AlexJetWork*)getScratchAddr(0);
SVECTOR g_MagicEyePos[2] = {{-200, -4200, 2500}, {200, -4200, 2500}};
AlexBeamWork* g_MagicBeamWork = (AlexBeamWork*)getScratchAddr(0);
AlexFireWork* g_MagicFireWork = (AlexFireWork*)getScratchAddr(0);
AlexSweepWork* g_MagicSweepWork = (AlexSweepWork*)getScratchAddr(0);
ModelRenderDesc g_MagicBallModel = {
    g_AlexBallModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
