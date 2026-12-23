//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect debucho, after its pictures and models.
#include "../magic/effect_data.h"
#define CAM_NO_PROJECTION
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

extern s32 g_BattleShadowModel[];
extern s32 g_DebuchoRingModel[];
extern SpriteAnim g_DebuchoUnusedAnim;
extern SpriteAnim g_DebuchoUnusedAnim2;
extern SpriteAnim g_DebuchoUnusedAnim3;
extern SpriteAnim g_DebuchoUnusedAnim4;
extern SpriteAnim g_DebuchoUnusedAnim5;
extern SpriteAnim g_DebuchoUnusedAnim6;
extern SpriteAnim g_DebuchoUnusedAnim7;
extern SpriteAnim g_DebuchoUnusedAnim8;
extern SpriteAnim g_DebuchoUnusedAnim9;
extern SpriteAnim g_DebuchoUnusedAnim10;
extern SpriteAnim g_DebuchoUnusedAnim11;
extern SpriteAnim g_DebuchoUnusedAnim12;
extern SpriteAnim g_DebuchoUnusedAnim13;
extern SpriteAnim g_DebuchoUnusedAnim14;
extern SpriteAnim g_DebuchoUnusedAnim15;
extern SpriteAnim g_DebuchoUnusedAnim16;

MATRIX g_MagicScene = {0};
SVECTOR g_MagicSceneRotation = {0, 0, 0};
MATRIX g_MagicSpriteMatrix = {0};
s16 g_MagicCameraNear[] = {
    CAM_RELEASE(CAM_TARGET, 0), CAM_RELEASE(CAM_EYE, 0), CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -4000, -4000, -4000), CAM_MOVE_TO(CAM_EYE, 30, -8000, -8000, -8000),
    CAM_HOLD(CAM_TARGET, 30), CAM_HOLD(CAM_EYE, 30), CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, -5000, 0, -2500), CAM_MOVE_TO(CAM_TARGET, 12, 0, -8000, 0), CAM_HOLD(CAM_EYE, 12),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0), CAM_SET_POS(CAM_EYE, 13000, -15000, -13000), CAM_HOLD(CAM_TARGET, 48),
    CAM_HOLD(CAM_EYE, 48), CAM_SET_POS(CAM_TARGET, 0, 0, 0), CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15), CAM_HOLD(CAM_EYE, 15), CAM_END,
};
s16 g_MagicCameraFar[] = {
    CAM_RELEASE(CAM_TARGET, 0), CAM_RELEASE(CAM_EYE, 0), CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -4000, -4000, -4000), CAM_MOVE_TO(CAM_EYE, 30, -8000, -8000, -8000),
    CAM_HOLD(CAM_TARGET, 30), CAM_HOLD(CAM_EYE, 30), CAM_SET_POS(CAM_TARGET, 0, -10000, 0),
    CAM_SET_POS(CAM_EYE, -5000, 0, -2500), CAM_MOVE_TO(CAM_TARGET, 12, 0, -8000, 0), CAM_HOLD(CAM_EYE, 12),
    CAM_SET_POS(CAM_TARGET, 0, -1000, 0), CAM_SET_POS(CAM_EYE, 13000, -15000, -13000), CAM_HOLD(CAM_TARGET, 48),
    CAM_HOLD(CAM_EYE, 48), CAM_SET_POS(CAM_TARGET, 0, 0, 0), CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15), CAM_HOLD(CAM_EYE, 15), CAM_END,
};
ModelRenderDesc g_MagicShadow = {g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0};
MATRIX g_MagicShadowMatrix = {0};
MATRIX* g_MagicShadowView = (MATRIX*)getScratchAddr(0);
ModelRenderDesc g_MagicRing = {
    g_DebuchoRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
MATRIX g_MagicRingMatrix = {0};
MATRIX* g_MagicRingView = (MATRIX*)getScratchAddr(0);
s32* g_MagicDustFrames[16] = {
    &g_DebuchoUnusedAnim,
    &g_DebuchoUnusedAnim2,
    &g_DebuchoUnusedAnim3,
    &g_DebuchoUnusedAnim4,
    &g_DebuchoUnusedAnim5,
    &g_DebuchoUnusedAnim6,
    &g_DebuchoUnusedAnim7,
    &g_DebuchoUnusedAnim8,
    &g_DebuchoUnusedAnim9,
    &g_DebuchoUnusedAnim10,
    &g_DebuchoUnusedAnim11,
    &g_DebuchoUnusedAnim12,
    &g_DebuchoUnusedAnim13,
    &g_DebuchoUnusedAnim14,
    &g_DebuchoUnusedAnim15,
    &g_DebuchoUnusedAnim16,
};
SpriteRenderDesc g_MagicDust = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
TILE g_MagicFlash[2] = {
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
    {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE, 0, 0, 320, 166},
};
