//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect sting.
#include "../magic/effect_data.h"
#include "../magic/camera_script.h"
#include "../magic/effect_prims.h"

#define PAGE TPAGE(1, 1, 768, 0)
#define PALETTE(row) getClut(768, 255 + (row))

extern s32 g_MagicSwirlModel[];
extern SVECTOR g_StingSwirlFirstShape[];
extern SVECTOR g_StingSwirlShape[];
extern SVECTOR g_StingSwirlShape2[];
extern SVECTOR g_StingSwirlShape3[];
extern SVECTOR g_StingSwirlShape4[];
extern SVECTOR g_StingSwirlShape5[];
extern SVECTOR g_StingSwirlShape6[];
extern SVECTOR g_StingSwirlShape7[];

// g_MagicDustFrames of the code
static SPRITE_ANIM(16) s_DustAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(0, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 0, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 64, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE, PALETTE(0), 64, 63, 64, 64),
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE, PALETTE(0), 64, 64, 64, 62),
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE, PALETTE(0), 64, 63, 64, 62),
    },
};

MATRIX g_MagicScene = {0};
SVECTOR g_MagicSceneAngles = {0, 0, 0};
ModelRenderDesc g_MagicStageModel = {0, MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
TILE g_MagicClearTile = {PRIM_LENGTH(3), 0, 0, 0, PRIM_TILE};
POLY_FT4 g_MagicBgPoly = {
    PRIM_LENGTH(9), 128, 128, 128, SPRITE_POLY_TRANS, 0, 0, 127, 224, 0, 0, 0, 127, 224, TPAGE(0, 0, 0, 256), 0, 0, 127,
    224, 0, 0, 0, 127, 224,
};
s16 g_MagicCameraScript[] = {
    CAM_RELEASE(CAM_TARGET, 0),
    CAM_RELEASE(CAM_EYE, 0),
    CAM_SET_POS(CAM_TARGET, 0, 0, -5000),
    CAM_SET_POS(CAM_EYE, -15000, -5000, 3000),
    CAM_HOLD(CAM_TARGET, 10),
    CAM_HOLD(CAM_EYE, 10),
    CAM_MOVE_TO(CAM_TARGET, 28, 0, 0, 2500),
    CAM_HOLD(CAM_EYE, 28),
    CAM_SET_POS(CAM_TARGET, 0, 0, 2500),
    CAM_SET_POS(CAM_EYE, -1000, -4000, -3000),
    CAM_MOVE_TO(CAM_TARGET, 45, 0, -3500, 2500),
    CAM_MOVE_TO(CAM_EYE, 45, -1000, -4000, -5000),
    CAM_END,
};
MATRIX g_MagicSpriteMatrix = {0};
SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
MATRIX g_MagicPictureView = {{{334, 0, 0}, {0, 0, 0x400}, {0, 0x400, 0}}, {0, 0, 3200}};
MATRIX g_MagicPicturePlace = {{{0, 0, -0x1000}, {0, 0x1000, 0}, {0x1000, 0, 0}}, {0, 0, 0}};
RECT g_MagicPictureRect = {896, 0, 128, 255};
s32 g_MagicSwirlDust = 0;
s32 g_MagicSwirlSide = 0;
SVECTOR g_MagicSwirlDustAngles = {0, -128, 0};
VECTOR g_MagicSwirlDustScale = {0x1000, 0x1000, 0xD00};
ModelRenderDesc g_MagicSwirl = {g_MagicSwirlModel, MODEL_MIRROR_X | MODEL_DEPTH_CUE, 0, 0x1000, TPAGE(0, 2, 0, 0), 0};
// the shape that the model has at first, not read
SVECTOR* g_MagicSwirlFirstShape = g_StingSwirlFirstShape;
SVECTOR* g_MagicSwirlShapes[7] = {
    g_StingSwirlShape, g_StingSwirlShape2, g_StingSwirlShape3, g_StingSwirlShape4, g_StingSwirlShape5,
    g_StingSwirlShape6, g_StingSwirlShape7,
};
SVECTOR g_MagicSwirlAngles = {0, 0, 0};
VECTOR g_MagicSwirlScale = {0x1000, 0x1000, 0xD00};
