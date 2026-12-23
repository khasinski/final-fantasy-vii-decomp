//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect debucho, after its pictures and models.
#include "../magic/effect_data.h"
#define CAM_NO_PROJECTION
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

extern s32 g_BattleShadowModel[];
extern s32 g_DebuchoRingModel[];
extern SpriteAnim g_DebuchoDustAnim0;
extern SpriteAnim g_DebuchoDustAnim1;
extern SpriteAnim g_DebuchoDustAnim2;
extern SpriteAnim g_DebuchoDustAnim3;
extern SpriteAnim g_DebuchoDustAnim4;
extern SpriteAnim g_DebuchoDustAnim5;
extern SpriteAnim g_DebuchoDustAnim6;
extern SpriteAnim g_DebuchoDustAnim7;
extern SpriteAnim g_DebuchoDustAnim8;
extern SpriteAnim g_DebuchoDustAnim9;
extern SpriteAnim g_DebuchoDustAnim10;
extern SpriteAnim g_DebuchoDustAnim11;
extern SpriteAnim g_DebuchoDustAnim12;
extern SpriteAnim g_DebuchoDustAnim13;
extern SpriteAnim g_DebuchoDustAnim14;
extern SpriteAnim g_DebuchoDustAnim15;

MATRIX g_MagicScene = {0};
SVECTOR g_MagicSceneRotation = {0, 0, 0};
MATRIX g_MagicSpriteMatrix = {0};
s16 g_MagicCameraNear[] = {
    CAM_RELEASE(CAM_TARGET, 0),
    CAM_RELEASE(CAM_EYE, 0),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -4000, -4000, -4000),
    CAM_MOVE_TO(CAM_EYE, 30, -8000, -8000, -8000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, -5000, 0, -2500),
    CAM_MOVE_TO(CAM_TARGET, 12, 0, -8000, 0),
    CAM_HOLD(CAM_EYE, 12),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, 13000, -15000, -13000),
    CAM_HOLD(CAM_TARGET, 48),
    CAM_HOLD(CAM_EYE, 48),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
};
s16 g_MagicCameraFar[] = {
    CAM_RELEASE(CAM_TARGET, 0),
    CAM_RELEASE(CAM_EYE, 0),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -4000, -4000, -4000),
    CAM_MOVE_TO(CAM_EYE, 30, -8000, -8000, -8000),
    CAM_HOLD(CAM_TARGET, 30),
    CAM_HOLD(CAM_EYE, 30),
    CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, -5000, 0, -2500),
    CAM_MOVE_TO(CAM_TARGET, 12, 0, -8000, 0),
    CAM_HOLD(CAM_EYE, 12),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0),
    CAM_SET_POS(CAM_EYE, 13000, -15000, -13000),
    CAM_HOLD(CAM_TARGET, 48),
    CAM_HOLD(CAM_EYE, 48),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
};
ModelRenderDesc g_MagicShadow = {g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0};
MATRIX g_MagicShadowMatrix = {0};
MATRIX* g_MagicShadowView = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicRing = {
    g_DebuchoRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicRingMatrix = {0};
MATRIX* g_MagicRingView = (MATRIX*)getScratchAddr(0);
SpriteAnim* g_MagicDustFrames[16] = {
    &g_DebuchoDustAnim0,
    &g_DebuchoDustAnim1,
    &g_DebuchoDustAnim2,
    &g_DebuchoDustAnim3,
    &g_DebuchoDustAnim4,
    &g_DebuchoDustAnim5,
    &g_DebuchoDustAnim6,
    &g_DebuchoDustAnim7,
    &g_DebuchoDustAnim8,
    &g_DebuchoDustAnim9,
    &g_DebuchoDustAnim10,
    &g_DebuchoDustAnim11,
    &g_DebuchoDustAnim12,
    &g_DebuchoDustAnim13,
    &g_DebuchoDustAnim14,
    &g_DebuchoDustAnim15,
};
SpriteRenderDesc g_MagicDust = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
TILE g_MagicFlash[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
};
