//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect gospel, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/gospel.h"
#include "../magic/camera_script.h"

typedef struct MagicChunkWork MagicChunkWork; // of gospel_shafts.c
typedef struct MagicColumnWork MagicColumnWork; // of gospel_shafts.c
typedef struct MagicDomeWork MagicDomeWork; // of gospel_dome.c
typedef struct MagicDropWork MagicDropWork; // of gospel_rain.c
typedef struct MagicShaftWork MagicShaftWork; // of gospel_shafts.c

extern SpriteAnim g_MagicSplashFrames;
extern s32 g_GospelBeamModel[];
extern s32 g_GospelBeamEndModel[];
extern s32 g_GospelChunkModel[];
extern SVECTOR g_GospelChunkVertices1[];
extern SVECTOR g_GospelChunkVertices2[];
extern SVECTOR g_GospelChunkVertices3[];
extern SVECTOR g_GospelChunkVertices4[];
extern SVECTOR g_GospelChunkVertices5[];
extern SVECTOR g_GospelChunkVertices6[];
extern SVECTOR g_GospelChunkVertices7[];
extern SVECTOR g_GospelChunkVertices8[];
extern SVECTOR g_GospelChunkVertices9[];
extern SVECTOR g_GospelChunkVertices10[];
extern s32 g_GospelShaftModel[];
extern s32 g_GospelFlareModel[];
extern SpriteAnim g_MagicBurstFrames;

MATRIX g_MagicScene = {0};
SVECTOR g_MagicSceneAngles = {0, 0, 0};
MATRIX g_MagicSpriteMatrix = {0};
s16 g_MagicCameraScriptA[] = {
    CAM_SET_POS(CAM_TARGET, 0, -650, 250),
    CAM_SET_POS(CAM_EYE, 400, -800, 600),
    CAM_HOLD(CAM_TARGET, 13),
    CAM_HOLD(CAM_EYE, 13),
    CAM_HOLD(CAM_TARGET, 8),
    CAM_DOLLY_TO(CAM_EYE, 8, 1000, -1000, -1000),
    CAM_HOLD(CAM_TARGET, 8),
    CAM_DOLLY_TO(CAM_EYE, 8, -1000, -2000, -1000),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, -400, 300),
    CAM_DOLLY_TO(CAM_EYE, 10, -1000, -600, 6000),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, -700, 300),
    CAM_SET_POS(CAM_EYE, 0, -1200, 1300),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 30, 0, 0, 1000),
    CAM_MOVE_TO(CAM_EYE, 30, 0, -7500, 7000),
    CAM_SET_POS(CAM_TARGET, 0, -8000, 0),
    CAM_SET_POS(CAM_EYE, 0, -5000, -1000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -2000, -5000, 10000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_END,
};
s16 g_MagicCameraScriptB[] = {
    CAM_SET_POS(CAM_TARGET, 0, -650, 250),
    CAM_SET_POS(CAM_EYE, 400, -800, 600),
    CAM_HOLD(CAM_TARGET, 13),
    CAM_HOLD(CAM_EYE, 13),
    CAM_HOLD(CAM_TARGET, 8),
    CAM_DOLLY_TO(CAM_EYE, 8, 1000, -1000, -1000),
    CAM_HOLD(CAM_TARGET, 8),
    CAM_DOLLY_TO(CAM_EYE, 8, -1000, -2000, -1000),
    CAM_MOVE_TO(CAM_TARGET, 10, 0, -400, 300),
    CAM_DOLLY_TO(CAM_EYE, 10, -1000, -600, 6000),
    CAM_HOLD(CAM_TARGET, 25),
    CAM_HOLD(CAM_EYE, 25),
    CAM_SET_POS(CAM_TARGET, 0, -700, 300),
    CAM_SET_POS(CAM_EYE, 0, -1200, 1300),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 30, 0, 0, 1000),
    CAM_MOVE_TO(CAM_EYE, 30, 0, -7500, 7000),
    CAM_SET_POS(CAM_TARGET, 0, -8000, 0),
    CAM_SET_POS(CAM_EYE, 0, -5000, -1000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -2000, -5000, 10000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_END,
};
s32 g_MagicRingTimer = 0;
SpriteRenderDesc g_MagicSplash = {&g_MagicSplashFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
MATRIX g_MagicSplashPlace = {{{0x1000, 0, 0}, {0, 0, -0x1000}, {0, 0x1000, 0}}, {0, 0, 0}};
MATRIX* g_MagicSplashMatrix = (MATRIX*)getScratchAddr(0);
MagicDropWork* g_MagicDropWork = (MagicDropWork*)getScratchAddr(0);
MATRIX g_MagicDomePlace = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 300}};
MagicDomeWork* g_MagicDomeWork = (MagicDomeWork*)getScratchAddr(0);
ModelRenderDesc g_MagicBeam = {g_GospelBeamModel, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicBeamPlace = {{{0x500, 0, 0}, {0, 0x500, 0}, {0, 0, 0x500}}, {0, 0, 1300}};
MATRIX* g_MagicBeamMatrix = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicBeamEnd = {g_GospelBeamEndModel, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicBeamEndPlace = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, -10000, 0}};
MATRIX* g_MagicBeamEndMatrix = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicChunk = {g_GospelChunkModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
SVECTOR* g_MagicChunkShapes[CHUNK_SHAPES] = {
    g_GospelChunkVertices1, g_GospelChunkVertices2, g_GospelChunkVertices3, g_GospelChunkVertices4,
    g_GospelChunkVertices5, g_GospelChunkVertices6, g_GospelChunkVertices7, g_GospelChunkVertices8,
    g_GospelChunkVertices9, g_GospelChunkVertices10,
};
MagicChunkWork* g_MagicChunkWork = (MagicChunkWork*)getScratchAddr(0);
ModelRenderDesc g_MagicShaft = {
    g_GospelShaftModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MagicShaftWork* g_MagicShaftWork = (MagicShaftWork*)getScratchAddr(0);
ModelRenderDesc g_MagicFlare = {
    g_GospelFlareModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicFlareMatrix = {0};
ModelRenderDesc g_MagicColumn = {
    g_GospelShaftModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MagicColumnWork* g_MagicColumnWork = (MagicColumnWork*)getScratchAddr(0);
SpriteRenderDesc g_MagicBurst = {&g_MagicBurstFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
CVECTOR g_MagicBurstColor = {128, 128, 128, 0};
CVECTOR g_MagicBurstFarColors[3] = {{128, 64, 64, 0}, {64, 128, 64, 0}, {64, 64, 128, 0}};
